#ifndef HEADSTART_DETAIL_START_ARGUMENTS_HPP
#define HEADSTART_DETAIL_START_ARGUMENTS_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Windows gives a program one text with all of its arguments. Microsoft's
/// "Parsing C++ command-line arguments" says how to split it.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

/// Reads the next character of an argument, or a row of backslashes with the
/// quotation mark behind them. Two backslashes in front of such a mark stand
/// for one, and a single one says that the mark is a part of the argument.
constexpr void copy_piece(const char *&from, char *&to, bool &quoted) {
  size_t row = 0;
  while (from[row] == '\\') {
    ++row;
  }
  const bool has_mark = from[row] == '"';
  for (size_t i = 0; i < (has_mark ? row / 2 : row); ++i) {
    *to++ = '\\';
  }
  from += row;
  if (has_mark) {
    // Inside of quotation marks, two of them stand for one, too.
    const bool twice = quoted && row % 2 == 0 && from[1] == '"';
    if (twice || row % 2 != 0) {
      *to++ = '"';
    } else {
      quoted = !quoted;
    }
    from += twice ? 2 : 1;
  } else if (row == 0) {
    *to++ = *from++;
  }
}

/// The same for the name of the program: there a backslash is only that.
constexpr void copy_letter(const char *&from, char *&to, bool &quoted) {
  if (*from == '"') {
    quoted = !quoted;
  } else {
    *to++ = *from;
  }
  ++from;
}

constexpr bool is_gap(char letter) { return letter == ' ' || letter == '\t'; }

/// One argument with its end, and the letter behind it.
constexpr void copy_argument(const char *&from, char *&to, bool is_name) {
  bool quoted = false;
  while (*from != '\0' && (quoted || !start::is_gap(*from))) {
    if (is_name) {
      start::copy_letter(from, to, quoted);
    } else {
      start::copy_piece(from, to, quoted);
    }
  }
  from += *from == '\0' ? 0 : 1;
  *to++ = '\0';
}

/// Splits the text at its gaps, in its own memory, and gives the number of
/// arguments. There has to be room for one more, which is nullptr.
constexpr int split_arguments(char *text, char **arguments) {
  const char *from = text;
  char *to = text;
  int count = 0;
  for (; *from != '\0'; ++count) {
    arguments[count] = to;
    start::copy_argument(from, to, count == 0);
    while (start::is_gap(*from)) {
      ++from;
    }
  }
  arguments[count] = nullptr;
  return count;
}

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
