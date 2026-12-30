#ifndef HEADSTART_DETAIL_HASH_HPP
#define HEADSTART_DETAIL_HASH_HPP

#include "arithmetic.hpp"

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

template <class To, class From>
constexpr To raw_bits(const From &value) noexcept {
  static_assert(sizeof(To) == sizeof(From));
#if HEADSTART_HAS_BUILTIN(__builtin_bit_cast) || HEADSTART_MSVC ||             \
    HEADSTART_GCC >= 11
  return __builtin_bit_cast(To, value);
#else
  To bits{};
  __builtin_memcpy(&bits, &value, sizeof(To));
  return bits;
#endif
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
#ifdef __SIZEOF_INT128__
  const uint128 product = static_cast<uint128>(a) * b;
  return static_cast<unsigned long long>(product) ^
         static_cast<unsigned long long>(product >> 64U);
#else
  const unsigned long long low = (a & 0xffffffff) * (b & 0xffffffff);
  const unsigned long long left = ((a >> 32) * (b & 0xffffffff)) + (low >> 32);
  const unsigned long long right =
      ((a & 0xffffffff) * (b >> 32)) + (left & 0xffffffff);
  const unsigned long long high = ((a >> 32) * (b >> 32)) + (left >> 32);
  return ((right << 32) | (low & 0xffffffff)) ^ (high + (right >> 32));
#endif
}

/// The next bytes of a text as one number, the same in a constant and at run
/// time. Bytes that are missing count as 0.
template <class Char>
constexpr unsigned long long load_text(const Char *from,
                                       size_t count) noexcept {
  unsigned long long all = 0;
  if (!__builtin_is_constant_evaluated()) {
#if HEADSTART_MSVC
    for (size_t i = 0; i < count * sizeof(Char); ++i) {
      reinterpret_cast<unsigned char *>(&all)[i] =
          reinterpret_cast<const unsigned char *>(from)[i];
    }
#else
    __builtin_memcpy(&all, from, count * sizeof(Char));
#endif
    return all;
  }
  constexpr size_t bits = 8 * sizeof(Char);
  for (size_t i = 0; i < count; ++i) {
    const unsigned long long one =
        static_cast<typename sized_integer<sizeof(Char)>::without_sign>(
            from[i]);
    const size_t place = HEADSTART_BIG_ENDIAN ? (64 / bits) - 1 - i : i;
    all |= one << (place * bits);
  }
  return all;
}

/// The hash of a text, or of any other row of whole numbers.
template <class Char>
constexpr size_t hash_text(const Char *text, size_t length) noexcept {
  // Two numbers with as many ones as zeros, and no pattern.
  constexpr unsigned long long a = 0x9e3779b97f4a7c15;
  constexpr unsigned long long b = 0xd1b54a32d192ed03;
  constexpr size_t word = 8 / sizeof(Char);
  unsigned long long state = (length * sizeof(Char)) + a;
  while (length > 2 * word) {
    state = detail::fold(detail::load_text(text, word) ^ a,
                         detail::load_text(text + word, word) ^ state);
    text += 2 * word;
    length -= 2 * word;
  }
  const size_t half = length < word ? length : word;
  state = detail::fold(detail::load_text(text, half) ^ b,
                       detail::load_text(text + half, length - half) ^ state);
  return detail::hash_number(detail::fold(state, a));
}
} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
