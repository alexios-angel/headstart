#ifndef HEADSTART_DETAIL_HASH_HPP
#define HEADSTART_DETAIL_HASH_HPP

#include "arithmetic.hpp"
#include "wide_multiply.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Numbers made of values, by which a table finds them again. A hash of a whole
/// number is that number: the tables of Headstart mix it themselves, so this
/// costs nothing.
namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
struct no_hash {
  no_hash() = delete;
  no_hash(const no_hash &) = delete;
  no_hash &operator=(const no_hash &) = delete;
};

template <class T> constexpr size_t hash_number(T value) noexcept {
  if constexpr (sizeof(T) <= sizeof(size_t)) {
    return static_cast<size_t>(value);
  } else {
    return static_cast<size_t>(value) ^
           detail::hash_number(
               static_cast<
                   unsigned_of<conditional_t<sizeof(T) == 16, long long, int>>>(
                   value >> (4 * sizeof(T))));
  }
}

/// Equal numbers have equal hashes, so 0.0 and -0.0 need the same.
template <class T> constexpr size_t hash_float(T value) noexcept {
  if (value == 0) {
    return 0;
  }
  if constexpr (sizeof(T) <= 4) {
    return detail::raw_bits<typename sized_integer<sizeof(T)>::without_sign>(
        value);
  } else if constexpr (sizeof(T) == 8) {
    return detail::hash_number(detail::raw_bits<unsigned long long>(value));
  } else {
    // Some of its bytes may be no part of the number. Two doubles say it all.
    size_t halvings = 0;
    while (!is_nan(value) && value / 2 != value &&
           (value > T(0x1p1023) || value < T(-0x1p1023))) {
      value *= T(0x1p-512);
      ++halvings;
    }
    const auto near = static_cast<double>(value);
    const size_t first = detail::hash_float(near) + halvings;
    if (is_nan(value) || T(near) == value) {
      return first;
    }
    return (first * 31) + detail::hash_float(static_cast<double>(value - near));
  }
}

template <class T>
inline constexpr int hash_kind =
    is_integer<T>                                  ? 1
    : is_float<T>                                  ? 2
    : __is_enum(T) && is_same_v<T, remove_cv_t<T>> ? 3
                                                   : 0;
template <class T, int = hash_kind<T>> struct hash_of : no_hash {};
template <class T> struct hash_of<T, 1> {
  [[nodiscard]] constexpr size_t operator()(T value) const noexcept {
    return detail::hash_number(value);
  }
};
template <class T> struct hash_of<T, 2> {
  [[nodiscard]] constexpr size_t operator()(T value) const noexcept {
    return detail::hash_float(value);
  }
};
template <class T> struct hash_of<T, 3> {
  [[nodiscard]] constexpr size_t operator()(T value) const noexcept {
    return detail::hash_number(static_cast<__underlying_type(T)>(value));
  }
};
} // namespace detail

/// Makes a number of a value. Specialise it for your own types.
template <class T> struct hash : detail::hash_of<T> {};
template <class T> struct hash<T *> {
  // No constant can know where an object will be.
  [[nodiscard]] size_t operator()(T *value) const noexcept {
    return reinterpret_cast<size_t>(value);
  }
};
template <> struct hash<nullptr_t> {
  [[nodiscard]] constexpr size_t operator()(nullptr_t) const noexcept {
    return 0;
  }
};

namespace detail {
/// The hash of a class that owns a pointer: that of the pointer.
template <class Owner, class Pointer = decltype(declval<const Owner &>().get()),
          bool = is_constructible_v<hash<Pointer>>>
struct hash_of_owner : no_hash {};
template <class Owner, class Pointer>
struct hash_of_owner<Owner, Pointer, true> {
  [[nodiscard]] constexpr size_t operator()(const Owner &owner) const
      noexcept(noexcept(hash<Pointer>()(owner.get()))) {
    return hash<Pointer>()(owner.get());
  }
};

/// Multiplies two numbers and folds the long result, so that every bit of both
/// has a say in it.
constexpr unsigned long long fold(unsigned long long a,
                                  unsigned long long b) noexcept {
  const wide_number product = detail::multiply_wide(a, b);
  return product.low ^ product.high;
}

/// This many bytes of a text as one number, the same in a constant and at run
/// time.
template <size_t Bytes, class Char>
constexpr unsigned long long load_text(const Char *from) noexcept {
  if (!__builtin_is_constant_evaluated()) {
    typename sized_integer<Bytes>::without_sign bytes = 0;
#if HEADSTART_MSVC
    for (size_t i = 0; i < Bytes; ++i) {
      reinterpret_cast<unsigned char *>(&bytes)[i] =
          reinterpret_cast<const unsigned char *>(from)[i];
    }
#else
    __builtin_memcpy(&bytes, from, Bytes);
#endif
    return bytes;
  }
  constexpr size_t count = Bytes / sizeof(Char);
  unsigned long long all = 0;
  for (size_t i = 0; i < count; ++i) {
    const unsigned long long one =
        static_cast<typename sized_integer<sizeof(Char)>::without_sign>(
            from[i]);
    const size_t place = HEADSTART_BIG_ENDIAN ? count - 1 - i : i;
    all |= one << (place * 8 * sizeof(Char));
  }
  return all;
}

/// All bytes of a text that has no more than 16, in two numbers. Those of a
/// shorter one are there twice, so that nothing has to ask for the length.
template <class Char>
constexpr wide_number load_short_text(const Char *text,
                                      size_t length) noexcept {
  if (length == 0) {
    return {0, 0};
  }
  if constexpr (sizeof(Char) == 8) {
    const auto last = detail::load_text<8>(text + length - 1);
    return {detail::load_text<8>(text), last};
  } else {
    constexpr size_t half = 4 / sizeof(Char);
    if (length >= half) {
      const size_t step = length / (2 * half) * half;
      const Char *const last = text + length - half;
      return {
          detail::load_text<4>(text) << 32U | detail::load_text<4>(text + step),
          detail::load_text<4>(last) << 32U | detail::load_text<4>(last - step),
      };
    }
    // There are three letters at most: the first, the middle and the last one.
    const auto middle = detail::load_text<sizeof(Char)>(text + (length / 2));
    const auto last = detail::load_text<sizeof(Char)>(text + length - 1);
    return {detail::load_text<sizeof(Char)>(text), middle << 32U | last};
  }
}

/// The hash of a text, or of any other row of whole numbers.
template <class Char>
constexpr size_t hash_text(const Char *text, size_t length) noexcept {
  // Numbers with as many ones as zeros, and no pattern.
  constexpr unsigned long long a = 0x9e3779b97f4a7c15;
  constexpr unsigned long long b = 0xd1b54a32d192ed03;
  constexpr unsigned long long c = 0x8bb84b93962eacc9;
  constexpr size_t word = 8 / sizeof(Char);
  unsigned long long state = (length * sizeof(Char)) + a;
  if (length <= 2 * word) {
    const wide_number all = detail::load_short_text(text, length);
    return detail::hash_number(detail::fold(all.high ^ b, all.low ^ state));
  }
  const auto mix = [text](size_t at, unsigned long long with,
                          unsigned long long before) {
    // Visual Studio doesn't find `word` in here without a capture, and others
    // warn of one.
    const Char *const next = text + at + (8 / sizeof(Char));
    return detail::fold(detail::load_text<8>(text + at) ^ with,
                        detail::load_text<8>(next) ^ before);
  };
  // Three products at once, of which none waits for another one.
  unsigned long long second = state;
  unsigned long long third = state;
  size_t at = 0;
  for (; at + (8 * word) < length; at += 6 * word) {
    state = mix(at, a, state);
    second = mix(at + (2 * word), b, second);
    third = mix(at + (4 * word), c, third);
  }
  // Up to 64 bytes are left, and are read from both ends to the middle.
  if (at + (4 * word) < length) {
    second ^= mix(at + (2 * word), b, state);
    third ^= mix(length - (4 * word), c, state);
  }
  state = mix(at, a, state) ^ second ^ third;
  return detail::hash_number(mix(length - (2 * word), b, state));
}
} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
