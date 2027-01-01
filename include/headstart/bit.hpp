#ifndef HEADSTART_BIT_HPP
#define HEADSTART_BIT_HPP

#include "detail/arithmetic.hpp"
#include "detail/bits.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Work with the bits of whole numbers, as in <bit>. The functions take types
/// without a sign.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Which end of a number comes first in memory.
enum class endian {
  little = 1234,
  big = 4321,
  native = HEADSTART_BIG_ENDIAN ? big : little,
};

namespace detail {
template <class To, class From>
inline constexpr bool bits_fit =
    sizeof(To) == sizeof(From) && __is_trivially_copyable(To) &&
    __is_trivially_copyable(From);
} // namespace detail

#if HEADSTART_HAS_BUILTIN(__builtin_bit_cast) || HEADSTART_MSVC
/// The same bytes as an object of another type.
template <class To, class From,
          enable_if_t<detail::bits_fit<To, From>, int> = 0>
[[nodiscard]] constexpr To bit_cast(const From &value) noexcept {
  return __builtin_bit_cast(To, value);
}
#else
template <class To, class From,
          enable_if_t<detail::bits_fit<To, From>, int> = 0>
[[nodiscard]] inline To bit_cast(const From &value) noexcept {
  To result;
  __builtin_memcpy(&result, &value, sizeof(To));
  return result;
}
#endif

namespace detail {
/// The types that these functions are for.
template <class T>
using bits_only =
    enable_if_t<is_integer<T> &&static_cast<T>(-1) >= static_cast<T>(0) &&
                    !is_same_v<T, bool> && !is_same_v<T, char> &&
                    !is_same_v<T, wchar_t> &&
#ifdef __cpp_char8_t
                    !is_same_v<T, char8_t> &&
#endif
                    !is_same_v<T, char16_t> && !is_same_v<T, char32_t>,
                int>;
template <class T>
inline constexpr int bits_of = static_cast<int>(sizeof(T)) * 8;
} // namespace detail

/// How many bits a number has before its first 1.
template <class T, detail::bits_only<T> = 0>
[[nodiscard]] constexpr int countl_zero(T value) noexcept {
  if (value == 0) {
    return detail::bits_of<T>;
  }
  if constexpr (sizeof(T) > 8) {
    const auto high = static_cast<detail::uint64>(value >> 64);
    return high != 0
               ? detail::leading_zeros(high)
               : 64 + detail::leading_zeros(static_cast<detail::uint64>(value));
  } else {
    return detail::leading_zeros(value) - (64 - detail::bits_of<T>);
  }
}
template <class T, detail::bits_only<T> = 0>
[[nodiscard]] constexpr int countr_zero(T value) noexcept {
  if (value == 0) {
    return detail::bits_of<T>;
  }
  if constexpr (sizeof(T) > 8) {
    const auto low = static_cast<detail::uint64>(value);
    return low != 0 ? detail::trailing_zeros(low)
                    : 64 + detail::trailing_zeros(
                               static_cast<detail::uint64>(value >> 64));
  } else {
    return detail::trailing_zeros(value);
  }
}
template <class T, detail::bits_only<T> = 0>
[[nodiscard]] constexpr int countl_one(T value) noexcept {
  return headstart::countl_zero(static_cast<T>(~value));
}
template <class T, detail::bits_only<T> = 0>
[[nodiscard]] constexpr int countr_one(T value) noexcept {
  return headstart::countr_zero(static_cast<T>(~value));
}
/// How many bits are 1.
template <class T, detail::bits_only<T> = 0>
[[nodiscard]] constexpr int popcount(T value) noexcept {
  if constexpr (sizeof(T) > 8) {
    return detail::count_ones(static_cast<detail::uint64>(value)) +
           detail::count_ones(static_cast<detail::uint64>(value >> 64));
  } else {
    return detail::count_ones(value);
  }
}

/// How many bits the number needs: 3 for 5, and 0 for 0.
template <class T, detail::bits_only<T> = 0>
[[nodiscard]] constexpr int bit_width(T value) noexcept {
  return detail::bits_of<T> - headstart::countl_zero(value);
}
/// Whether it is a power of two.
template <class T, detail::bits_only<T> = 0>
[[nodiscard]] constexpr bool has_single_bit(T value) noexcept {
  return value != 0 && (value & (value - 1)) == 0;
}
/// The largest power of two that isn't above the number.
template <class T, detail::bits_only<T> = 0>
[[nodiscard]] constexpr T bit_floor(T value) noexcept {
  return value == 0 ? T(0)
                    : static_cast<T>(T(1) << (headstart::bit_width(value) - 1));
}
/// The smallest power of two that isn't below the number. It has to fit into T.
template <class T, detail::bits_only<T> = 0>
[[nodiscard]] constexpr T bit_ceil(T value) noexcept {
  if (value <= 1) {
    return 1;
  }
  const int width = headstart::bit_width(static_cast<T>(value - 1));
  // Beyond the width of T it isn't a constant, and at run time it is 0 or 1.
  const T one = 1;
  if constexpr (sizeof(T) < sizeof(int)) {
    return static_cast<T>(static_cast<unsigned>(one)
                          << (width + (width == detail::bits_of<T> ? 32 : 0)));
  } else {
    return static_cast<T>(one << width);
  }
}

template <class T, detail::bits_only<T> = 0>
[[nodiscard]] constexpr T rotr(T value, int places) noexcept;
/// Moves the bits to the left, and those that fall out come back on the right.
template <class T, detail::bits_only<T> = 0>
[[nodiscard]] constexpr T rotl(T value, int places) noexcept {
  const unsigned bits = detail::bits_of<T>;
  const unsigned left = static_cast<unsigned>(places) % bits;
  return left == 0 ? value
                   : static_cast<T>(static_cast<T>(value << left) |
                                    static_cast<T>(value >> (bits - left)));
}
template <class T, detail::bits_only<T>>
[[nodiscard]] constexpr T rotr(T value, int places) noexcept {
  const unsigned bits = detail::bits_of<T>;
  const unsigned right = static_cast<unsigned>(places) % bits;
  return right == 0 ? value
                    : static_cast<T>(static_cast<T>(value >> right) |
                                     static_cast<T>(value << (bits - right)));
}

/// The number with its bytes in the opposite order.
template <class T, enable_if_t<detail::is_integer<T>, int> = 0>
[[nodiscard]] constexpr T byteswap(T value) noexcept {
  const auto bits = static_cast<detail::unsigned_of<T>>(value);
  if constexpr (sizeof(T) > 8) {
    const auto low = static_cast<detail::uint64>(bits);
    const auto high = static_cast<detail::uint64>(bits >> 64);
    return static_cast<T>(
        static_cast<detail::unsigned_of<T>>(detail::swap_bytes(low)) << 64 |
        detail::swap_bytes(high));
  } else {
    return static_cast<T>(detail::swap_bytes(bits) >> (64 - (8 * sizeof(T))));
  }
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
