#ifndef HEADSTART_DETAIL_CHARACTERS_HPP
#define HEADSTART_DETAIL_CHARACTERS_HPP

#include "arithmetic.hpp"
#include "bits.hpp"
#include "blocks.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Characters as numbers: one digit, or eight of them as a word of 64 bits, for
/// tables that are written as a string.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Eight characters as one number, the first one in its lowest byte.
constexpr uint64 load_word(const char *from) noexcept {
  uint64 word = 0;
  if (__builtin_is_constant_evaluated()) {
    for (int i = 7; i >= 0; --i) {
      word = (word << 8U) | (static_cast<uint64>(from[i]) & 255U);
    }
    return word;
  }
  detail::copy_bytes(&word, from, 8);
  return HEADSTART_BIG_ENDIAN ? detail::swap_bytes(word) : word;
}

/// The value of each character as a digit. '$' is 36, and no digit of any base.
inline constexpr char digit_values[] =
    "$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$\0\1\2\3\4\5\6\7\10\11"
    "$$$$$$$\12\13\14\15\16\17\20\21\22\23\24\25\26\27\30\31\32\33\34\35\36"
    "\37\40\41\42\43$$$$$$\12\13\14\15\16\17\20\21\22\23\24\25\26\27\30\31"
    "\32\33\34\35\36\37\40\41\42\43$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$"
    "$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$"
    "$$$$$$$$$$$$$$$$$$$$$$$";

template <class Char> constexpr unsigned digit_value(Char letter) noexcept {
  const auto code =
      static_cast<typename sized_integer<sizeof(Char)>::without_sign>(letter);
  if constexpr (sizeof(Char) > 1) {
    if (code > 255) {
      return 36;
    }
  }
  return static_cast<unsigned>(digit_values[code]);
}
/// Whether a character is this small letter, or the same as a large one. A wide
/// character is looked at as a whole: many have a letter in their lowest byte.
template <class Char>
constexpr bool is_letter(Char letter, char small) noexcept {
  const auto code =
      static_cast<typename sized_integer<sizeof(Char)>::without_sign>(letter);
  return (code | 32U) == static_cast<unsigned char>(small);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
