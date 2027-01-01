#ifndef HEADSTART_DETAIL_CHAR_TRAITS_HPP
#define HEADSTART_DETAIL_CHAR_TRAITS_HPP

#include "arithmetic.hpp"
#include "blocks.hpp"
#include "relations.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What a text has to know about its characters. In a constant, clang and MSVC
/// can search and compare a whole text of char in one step.

#if defined(__clang__) || HEADSTART_MSVC
#define HEADSTART_CONSTANT_TEXT 1
#else
#define HEADSTART_CONSTANT_TEXT 0
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

template <class T>
inline constexpr bool is_character = is_one_of<T, char, wchar_t,
#ifdef __cpp_char8_t
                                               char8_t,
#endif
                                               char16_t, char32_t>;

/// How often a simple value stands in front of the first other one.
template <class Char>
constexpr size_t count_until(const Char *text, Char end) noexcept {
  size_t count = 0;
  while (text[count] != end) {
    ++count;
  }
  return count;
}
/// The same as the functions of char_traits, one character after the other.
template <class Traits, class Char>
constexpr int compare_each(const Char *a, const Char *b,
                           size_t count) noexcept {
  for (size_t i = 0; i < count; ++i) {
    if (a[i] != b[i]) {
      return Traits::lt(a[i], b[i]) ? -1 : 1;
    }
  }
  return 0;
}
template <class Char>
constexpr const Char *find_each(const Char *text, size_t count,
                                const Char &what) noexcept {
  for (size_t i = 0; i < count; ++i) {
    if (text[i] == what) {
      return text + i;
    }
  }
  return nullptr;
}

} // namespace detail

/// How the characters of a text are compared, searched and copied. A program
/// can give a text traits of its own, for example to ignore upper case. There
/// are no streams here, so the types for a place in one are plain numbers.
template <class Char> struct char_traits {
  static_assert(detail::is_character<Char>,
                "headstart::char_traits has nothing for this type: specialise "
                "it, or use one of the five types of characters");

  using char_type = Char;
  /// Has a value for each character, and one more for the end of a file.
  using int_type = conditional_t<
      is_same_v<Char, char>, int,
      conditional_t<sizeof(Char) == 2, unsigned short, unsigned int>>;
  using off_type = long long;
  using pos_type = long long;
  using state_type = int;
  using comparison_category =
      typename detail::later<std::strong_ordering, Char>::type;

  static constexpr void assign(Char &to, const Char &from) noexcept {
    to = from;
  }
  [[nodiscard]] static constexpr bool eq(Char a, Char b) noexcept {
    return a == b;
  }
  /// A char is compared as if it had no sign.
  [[nodiscard]] static constexpr bool lt(Char a, Char b) noexcept {
    if constexpr (is_same_v<Char, char>) {
      return static_cast<unsigned char>(a) < static_cast<unsigned char>(b);
    } else {
      return a < b;
    }
  }

  // NOLINTBEGIN(bugprone-branch-clone): a constant and a wide character go the
  // same way, each for a reason of its own.
  /// Negative, 0 or positive, as the first characters that differ.
  [[nodiscard]] static constexpr int compare(const Char *a, const Char *b,
                                             size_t count) noexcept {
    if (count == 0) {
      return 0; // Both may be nullptr.
    }
    if constexpr (sizeof(Char) != 1) {
      return detail::compare_each<char_traits>(a, b, count);
    } else if constexpr (HEADSTART_CONSTANT_TEXT) {
      return __builtin_memcmp(a, b, count);
    } else if (__builtin_is_constant_evaluated()) {
      return detail::compare_each<char_traits>(a, b, count);
    } else {
      return detail::compare_bytes(a, b, count);
    }
  }
  // GCC doesn't know that a long string isn't a short one, and warns of reads
  // behind the end of the short one.
  HEADSTART_TRUSTED_WRITES_BEGIN
  /// How many characters come before the 0 at the end of a text.
  [[nodiscard]] static constexpr size_t length(const Char *text) noexcept {
    if constexpr (!is_same_v<Char, char>) {
      return detail::count_until(text, Char());
    } else if constexpr (HEADSTART_CONSTANT_TEXT) {
      return __builtin_strlen(text);
    } else if (__builtin_is_constant_evaluated()) {
      return detail::count_until(text, Char());
    } else {
      return __builtin_strlen(text);
    }
  }
  // NOLINTEND(bugprone-branch-clone)
  HEADSTART_TRUSTED_WRITES_END
  /// The first one that is equal to a character, or nullptr.
  [[nodiscard]] static constexpr const Char *
  find(const Char *text, size_t count, const Char &what) noexcept {
    if (count == 0) {
      return nullptr;
    }
    if constexpr (sizeof(Char) == 1) {
      if (!__builtin_is_constant_evaluated()) {
        return static_cast<const Char *>(
            detail::find_byte(text, static_cast<unsigned char>(what), count));
      }
    }
#if HEADSTART_CONSTANT_TEXT
    if constexpr (is_same_v<Char, char>) {
      return __builtin_char_memchr(text, what, count);
    } else {
      return detail::find_each(text, count, what);
    }
#else
    return detail::find_each(text, count, what);
#endif
  }

  /// Copies characters to a place that may overlap.
  static constexpr Char *move(Char *to, const Char *from,
                              size_t count) noexcept {
    if (count == 0) {
      return to;
    }
    detail::shift_elements(to, from, count);
    return to;
  }
  /// Copies characters to a place that doesn't overlap.
  static constexpr Char *copy(Char *to, const Char *from,
                              size_t count) noexcept {
    if (count == 0) {
      return to;
    }
    if (!__builtin_is_constant_evaluated()) {
      detail::copy_bytes(to, from, count * sizeof(Char));
      return to;
    }
#ifdef __clang__
    return move(to, from, count);
#else
    for (size_t i = 0; i < count; ++i) {
      to[i] = from[i];
    }
    return to;
#endif
  }
  /// Writes one character so many times.
  static constexpr Char *assign(Char *to, size_t count, Char value) noexcept {
    if constexpr (sizeof(Char) == 1) {
      if (!__builtin_is_constant_evaluated()) {
        detail::fill_bytes(to, static_cast<unsigned char>(value), count);
        return to;
      }
    }
    for (size_t i = 0; i < count; ++i) {
      to[i] = value;
    }
    return to;
  }

  [[nodiscard]] static constexpr int_type eof() noexcept {
    return static_cast<int_type>(-1);
  }
  [[nodiscard]] static constexpr int_type not_eof(int_type c) noexcept {
    return c == eof() ? int_type(0) : c;
  }
  [[nodiscard]] static constexpr Char to_char_type(int_type c) noexcept {
    return static_cast<Char>(c);
  }
  [[nodiscard]] static constexpr int_type to_int_type(Char c) noexcept {
    if constexpr (is_same_v<Char, char>) {
      return static_cast<unsigned char>(c);
    } else {
      return static_cast<int_type>(c);
    }
  }
  [[nodiscard]] static constexpr bool eq_int_type(int_type a,
                                                  int_type b) noexcept {
    return a == b;
  }
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
