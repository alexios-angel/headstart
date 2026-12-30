#ifndef HEADSTART_DETAIL_LITERAL_HPP
#define HEADSTART_DETAIL_LITERAL_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

#if HEADSTART_TEXT_PARAMETERS
/// A text of any characters but char, as an argument of a template.
///
/// A function that returns a string makes the compiler read all of that type of
/// string. So u"text"s and its kind are templates: they cost nothing until
/// somebody writes one. "text"s is a plain function, as most programs use it.
template <class Char, size_t Size> struct literal {
  using char_type = Char;

  Char text[Size];
  size_t size = Size - 1;

  // NOLINTNEXTLINE(google-explicit-constructor): the compiler calls it.
  constexpr literal(const Char (&from)[Size]) noexcept
    requires(!is_same_v<Char, char>)
  {
    for (size_t i = 0; i < Size; ++i) {
      text[i] = from[i];
    }
  }
};
#endif

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
