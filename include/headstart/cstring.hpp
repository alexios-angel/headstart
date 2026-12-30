#ifndef HEADSTART_CSTRING_HPP
#define HEADSTART_CSTRING_HPP

#include "detail/error_text.hpp"
#include "detail/shift.hpp"

#if HEADSTART_MSVC
// It belongs to the compiler, not to its standard library, and declares the
// functions that GCC and clang know by themselves.
#include <vcruntime_string.h>
#endif

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <cstring>: blocks of bytes, and texts that end with a 0.
///
/// All but strtok() works in constants. There nobody may look at the bytes of
/// a value, so memcpy() and its relatives know the types of the rows that they
/// get, and make new values of their bytes. A `void *` has no such type, and
/// only clang can copy from one to another in a constant.
///
/// The header of std is little more than a list of names, and this one should
/// cost a compiler less. So it includes next to nothing. All its functions are
/// templates, some only for `int = 0`: GCC needs half as long to read those.

#if HEADSTART_HAS_BUILTIN(__builtin_bit_cast) || HEADSTART_MSVC
#define HEADSTART_BIT_CAST(type, value) __builtin_bit_cast(type, value)
#else
// GCC 10 has no other way, so there a constant only copies equal types.
#define HEADSTART_BIT_CAST(type, value) detail::copy_bits<type>(value)
#endif
#if HEADSTART_MSVC
#define HEADSTART_BLOCK_FUNCTION(name) ::name
#else
#define HEADSTART_BLOCK_FUNCTION(name) __builtin_##name
#endif
#if __STDC_HOSTED__ && !HEADSTART_MSVC
/// Lets the C library do it when a program runs. It is faster than any loop,
/// and in every program that isn't compiled as freestanding.
#define HEADSTART_ASK_C_LIBRARY(name, ...)                                     \
  if (!__builtin_is_constant_evaluated()) {                                    \
    return __builtin_##name(__VA_ARGS__);                                      \
  }                                                                            \
  static_assert(true)
#else
#define HEADSTART_ASK_C_LIBRARY(name, ...) static_assert(true)
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The bytes of a value of `Size` bytes.
template <size_t Size> struct byte_row {
  unsigned char of[Size];
};
#if !HEADSTART_HAS_BUILTIN(__builtin_bit_cast) && !HEADSTART_MSVC
template <class To, class From> To copy_bits(const From &value) noexcept {
  To made;
  __builtin_memcpy(&made, &value, sizeof(To));
  return made;
}
#endif

template <class> inline constexpr bool is_plain_byte = false;
template <> inline constexpr bool is_plain_byte<char> = true;
template <> inline constexpr bool is_plain_byte<unsigned char> = true;
/// Whether a constant can make a value of its bytes, or bytes of a value.
template <class T>
inline constexpr bool has_bytes =
    __is_trivially_copyable(T) && __is_assignable(T &, const T &);
/// A constant can't call it, and then the compiler says its name.
inline void only_simple_types_are_made_of_bytes() noexcept {}

template <class T>
[[nodiscard]] constexpr unsigned char byte_of(const T *row,
                                              size_t index) noexcept {
  if constexpr (is_plain_byte<T>) {
    return static_cast<unsigned char>(row[index]);
  } else if constexpr (has_bytes<T>) {
    return HEADSTART_BIT_CAST(byte_row<sizeof(T)>, row[index / sizeof(T)])
        .of[index % sizeof(T)];
  } else {
    detail::only_simple_types_are_made_of_bytes();
    return 0;
  }
}
/// The bytes of a row, or always the first one of it if `step` is 0.
template <class T> struct byte_source {
  const T *row;
  size_t step;
  [[nodiscard]] constexpr unsigned char at(size_t index) const noexcept {
    return detail::byte_of(row, index * step);
  }
};
/// Gives a value new bytes in front: `count` of those from `first` on.
template <class T, class Source>
constexpr void set_bytes(T &value, size_t count, const Source &from,
                         size_t first) noexcept {
  if constexpr (is_plain_byte<T>) {
    value = static_cast<T>(from.at(first));
  } else {
    byte_row<sizeof(T)> bytes{};
    if (count < sizeof(T)) {
      bytes = HEADSTART_BIT_CAST(byte_row<sizeof(T)>, value);
    }
    for (size_t i = 0; i < sizeof(T) && i < count; ++i) {
      bytes.of[i] = from.at(first + i);
    }
    value = HEADSTART_BIT_CAST(T, bytes);
  }
}
/// Gives a row new bytes from `first` on, where a value begins, to `last`.
template <class T, class Source>
constexpr void write_bytes(T *row, size_t first, size_t last,
                           const Source &from) noexcept {
  for (; first < last; first += sizeof(T)) {
    detail::set_bytes(row[first / sizeof(T)], last - first, from, first);
  }
}
/// What memcpy() and memmove() do in a constant. Values of the same type stay
/// whole, because some have no bytes there: pointers, for example.
template <class T, class U>
constexpr void copy_values(T *to, const U *from, size_t count) noexcept {
  if constexpr (has_bytes<T>) {
    detail::write_bytes(to, 0, count, byte_source<U>{from, 1});
  } else {
    detail::only_simple_types_are_made_of_bytes();
  }
}
template <class T>
constexpr void copy_values(T *to, const T *from, size_t count) noexcept {
  if constexpr (has_bytes<T>) {
    const size_t whole = count / sizeof(T);
    detail::shift_in_constant(to, from, whole);
    if (whole * sizeof(T) != count) {
      detail::write_bytes(to, whole * sizeof(T), count,
                          byte_source<T>{from, 1});
    }
  } else {
    detail::only_simple_types_are_made_of_bytes();
  }
}
/// What memset() does in a constant. The only pointer that a constant can make
/// of bytes is nullptr.
template <class T>
constexpr void fill_values(T *to, unsigned char byte, size_t count) noexcept {
  if constexpr (has_bytes<T>) {
    detail::write_bytes(to, 0, count, byte_source<unsigned char>{&byte, 0});
  } else {
    detail::only_simple_types_are_made_of_bytes();
  }
}
template <class T>
constexpr void fill_values(T **to, unsigned char byte, size_t count) noexcept {
  if (byte != 0 || count % sizeof(T *) != 0) {
    detail::only_simple_types_are_made_of_bytes();
  }
  for (size_t i = 0; i < count / sizeof(T *); ++i) {
    to[i] = nullptr;
  }
}
/// Where strtok() goes on.
inline char *rest_of_text = nullptr;

} // namespace detail

// Blocks of bytes. The second form of each function is for rows of a type that
// the compiler knows: `class = T &` leaves out `void`.

/// Copies bytes to a place that doesn't overlap, or to one that may.
template <int = 0>
constexpr void *memcpy(void *to, const void *from, size_t count) noexcept {
  return HEADSTART_BLOCK_FUNCTION(memcpy)(to, from, count);
}
template <class T, class U, class = T &, class = U &>
constexpr void *memcpy(T *to, const U *from, size_t count) noexcept {
  if (!__builtin_is_constant_evaluated()) {
    return HEADSTART_BLOCK_FUNCTION(memcpy)(static_cast<void *>(to), from,
                                            count);
  }
  detail::copy_values(to, from, count);
  return to;
}
template <int = 0>
constexpr void *memmove(void *to, const void *from, size_t count) noexcept {
  return HEADSTART_BLOCK_FUNCTION(memmove)(to, from, count);
}
template <class T, class U, class = T &, class = U &>
constexpr void *memmove(T *to, const U *from, size_t count) noexcept {
  if (!__builtin_is_constant_evaluated()) {
    return HEADSTART_BLOCK_FUNCTION(memmove)(static_cast<void *>(to), from,
                                             count);
  }
  detail::copy_values(to, from, count);
  return to;
}
/// Gives each byte the same value.
template <int = 0> void *memset(void *to, int byte, size_t count) noexcept {
  return HEADSTART_BLOCK_FUNCTION(memset)(to, byte, count);
}
template <class T, class = T &>
constexpr void *memset(T *to, int byte, size_t count) noexcept {
  if (!__builtin_is_constant_evaluated()) {
    return HEADSTART_BLOCK_FUNCTION(memset)(static_cast<void *>(to), byte,
                                            count);
  }
  detail::fill_values(to, static_cast<unsigned char>(byte), count);
  return to;
}
/// Negative, 0 or positive, as the first bytes that differ are ordered.
template <int = 0>
[[nodiscard]] constexpr int memcmp(const void *a, const void *b,
                                   size_t count) noexcept {
  return HEADSTART_BLOCK_FUNCTION(memcmp)(a, b, count);
}
template <class T, class U, class = T &, class = U &>
[[nodiscard]] constexpr int memcmp(const T *a, const U *b,
                                   size_t count) noexcept {
  if (!__builtin_is_constant_evaluated()) {
    return HEADSTART_BLOCK_FUNCTION(memcmp)(a, b, count);
  }
  for (size_t i = 0; i < count; ++i) {
    const int difference = detail::byte_of(a, i) - detail::byte_of(b, i);
    if (difference != 0) {
      return difference;
    }
  }
  return 0;
}
/// Where the first byte of this value is, or nullptr. In a row of bytes, the
/// place has the type of the row, because a constant can't cast a `void *`.
template <int = 0>
[[nodiscard]] const void *memchr(const void *from, int byte,
                                 size_t count) noexcept {
  return HEADSTART_BLOCK_FUNCTION(memchr)(from, byte, count);
}
template <int = 0>
[[nodiscard]] void *memchr(void *from, int byte, size_t count) noexcept {
  return const_cast<void *>(
      headstart::memchr(static_cast<const void *>(from), byte, count));
}
template <class T, class = T &, class = char[sizeof(T) == 1 ? 1 : -1]>
[[nodiscard]] constexpr T *memchr(T *from, int byte, size_t count) noexcept {
  if (!__builtin_is_constant_evaluated()) {
    // It goes through a function that isn't constexpr, see find_byte() in
    // detail/blocks.hpp. The cast is right: it is a place in the row.
    const void *const row = from;
    // NOLINTNEXTLINE(bugprone-casting-through-void)
    return static_cast<T *>(
        const_cast<void *>(headstart::memchr(row, byte, count)));
  }
  for (size_t i = 0; i < count; ++i) {
    if (detail::byte_of(from, i) == static_cast<unsigned char>(byte)) {
      return from + i;
    }
  }
  return nullptr;
}

// Texts that end with a 0

/// How many characters come before the 0.
template <int = 0>
[[nodiscard]] constexpr size_t strlen(const char *text) noexcept {
  if (!__builtin_is_constant_evaluated()) {
    return __builtin_strlen(text);
  }
  size_t count = 0;
  while (text[count] != '\0') {
    ++count;
  }
  return count;
}
/// Negative, 0 or positive, as two texts are ordered. strncmp() looks at no
/// more than `count` characters.
template <int = 0>
[[nodiscard]] constexpr int strncmp(const char *a, const char *b,
                                    size_t count) noexcept {
  HEADSTART_ASK_C_LIBRARY(strncmp, a, b, count);
  for (size_t i = 0; i < count; ++i) {
    if (a[i] != b[i] || a[i] == '\0') {
      return static_cast<unsigned char>(a[i]) -
             static_cast<unsigned char>(b[i]);
    }
  }
  return 0;
}
template <int = 0>
[[nodiscard]] constexpr int strcmp(const char *a, const char *b) noexcept {
  HEADSTART_ASK_C_LIBRARY(strcmp, a, b);
  return strncmp(a, b, static_cast<size_t>(-1));
}
/// The same as strcmp(), because there are no locales here.
template <int = 0>
[[nodiscard]] constexpr int strcoll(const char *a, const char *b) noexcept {
  return strcmp(a, b);
}

/// Where a character is for the first time, or for the last time, or nullptr.
/// The 0 at the end is a character, too.
template <int = 0>
[[nodiscard]] constexpr const char *strchr(const char *text, int c) noexcept {
  HEADSTART_ASK_C_LIBRARY(strchr, text, c);
  for (; *text != static_cast<char>(c); ++text) {
    if (*text == '\0') {
      return nullptr;
    }
  }
  return text;
}
template <int = 0>
[[nodiscard]] constexpr const char *strrchr(const char *text, int c) noexcept {
  HEADSTART_ASK_C_LIBRARY(strrchr, text, c);
  for (size_t i = strlen(text) + 1; i > 0; --i) {
    if (text[i - 1] == static_cast<char>(c)) {
      return text + i - 1;
    }
  }
  return nullptr;
}
/// How many characters in front are all among some others, or none of them is.
template <int = 0>
[[nodiscard]] constexpr size_t strspn(const char *text,
                                      const char *others) noexcept {
  HEADSTART_ASK_C_LIBRARY(strspn, text, others);
  size_t count = 0;
  while (text[count] != '\0' && strchr(others, text[count]) != nullptr) {
    ++count;
  }
  return count;
}
template <int = 0>
[[nodiscard]] constexpr size_t strcspn(const char *text,
                                       const char *others) noexcept {
  HEADSTART_ASK_C_LIBRARY(strcspn, text, others);
  size_t count = 0;
  while (strchr(others, text[count]) == nullptr) {
    ++count;
  }
  return count;
}
/// Where the first character is that is among some others, or nullptr.
template <int = 0>
[[nodiscard]] constexpr const char *strpbrk(const char *text,
                                            const char *others) noexcept {
  const char *const found = text + strcspn(text, others);
  return *found != '\0' ? found : nullptr;
}
/// Where a text is inside of another one, or nullptr.
template <int = 0>
[[nodiscard]] constexpr const char *strstr(const char *text,
                                           const char *what) noexcept {
  HEADSTART_ASK_C_LIBRARY(strstr, text, what);
  const size_t length = strlen(what);
  for (; strncmp(text, what, length) != 0; ++text) {
    if (*text == '\0') {
      return nullptr;
    }
  }
  return text;
}
// A text that may change is searched like one that may not.
// NOLINTBEGIN(misc-const-correctness): the C library has them so.
template <int = 0>
[[nodiscard]] constexpr char *strchr(char *text, int c) noexcept {
  return const_cast<char *>(strchr(static_cast<const char *>(text), c));
}
template <int = 0>
[[nodiscard]] constexpr char *strrchr(char *text, int c) noexcept {
  return const_cast<char *>(strrchr(static_cast<const char *>(text), c));
}
template <int = 0>
[[nodiscard]] constexpr char *strpbrk(char *text, const char *others) noexcept {
  return const_cast<char *>(strpbrk(static_cast<const char *>(text), others));
}
template <int = 0>
[[nodiscard]] constexpr char *strstr(char *text, const char *what) noexcept {
  return const_cast<char *>(strstr(static_cast<const char *>(text), what));
}
// NOLINTEND(misc-const-correctness)

/// Copies a text with its 0. strncpy() writes exactly `count` characters: it
/// fills up with 0, and a longer text ends without one.
template <class C> constexpr C *strcpy(C *to, const char *from) noexcept {
  headstart::memcpy(to, from, strlen(from) + 1);
  return to;
}
template <class C>
constexpr C *strncpy(C *to, const char *from, size_t count) noexcept {
  size_t length = 0;
  while (length < count && from[length] != '\0') {
    ++length;
  }
  headstart::memcpy(to, from, length);
  headstart::memset(to + length, 0, count - length);
  return to;
}
/// Copies a text behind another one. strncat() takes at most `count`
/// characters, and writes a 0 behind them.
template <class C> constexpr C *strcat(C *to, const char *from) noexcept {
  headstart::memcpy(to + strlen(to), from, strlen(from) + 1);
  return to;
}
template <class C>
constexpr C *strncat(C *to, const char *from, size_t count) noexcept {
  C *end = to + strlen(to);
  for (size_t i = 0; i < count && from[i] != '\0'; ++i) {
    *end++ = from[i];
  }
  *end = '\0';
  return to;
}
/// Copies as much of a text as there is room for, and says how long it is.
template <int = 0>
constexpr size_t strxfrm(char *to, const char *from, size_t count) noexcept {
  size_t length = 0;
  for (; from[length] != '\0'; ++length) {
    if (length + 1 < count) {
      to[length] = from[length];
    }
  }
  if (count > 0) {
    to[length < count ? length : count - 1] = '\0';
  }
  return length;
}

/// Cuts the next word out of a text, by a 0 in place of the character behind
/// it. `next` is where the text goes on, or nullptr at its end. The second form
/// remembers that by itself, so it can't be used for two texts at once, nor in
/// a constant.
template <int = 0>
constexpr char *strtok(char *text, const char *separators,
                       char *&next) noexcept {
  char *word = text != nullptr ? text : next;
  if (word == nullptr) {
    return nullptr;
  }
  word += strspn(word, separators);
  next = nullptr;
  if (*word == '\0') {
    return nullptr;
  }
  char *const end = word + strcspn(word, separators);
  if (*end != '\0') {
    *end = '\0';
    next = end + 1;
  }
  return word;
}
template <int = 0>
inline char *strtok(char *text, const char *separators) noexcept {
  return strtok(text, separators, detail::rest_of_text);
}

/// What the number of an error means. Nobody may write into the text.
template <int = 0> [[nodiscard]] constexpr char *strerror(int code) noexcept {
  return const_cast<char *>(detail::error_text(code));
}

} // namespace HEADSTART_ABI
} // namespace headstart

#undef HEADSTART_ASK_C_LIBRARY
#undef HEADSTART_BLOCK_FUNCTION
#undef HEADSTART_BIT_CAST

#endif
