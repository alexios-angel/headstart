#ifndef HEADSTART_TESTS_FORMAT_SAY_HPP
#define HEADSTART_TESTS_FORMAT_SAY_HPP

#include <headstart/format.hpp>

namespace hs = headstart;

/// Texts in an array: a constant can make them since C++17.
namespace say {

template <class Char> struct text {
  Char each[400]{};
  hs::size_t size = 0;

  [[nodiscard]] constexpr hs::basic_string_view<Char> view() const {
    return {static_cast<const Char *>(each), size};
  }
  friend constexpr bool operator==(const text &a,
                                   hs::basic_string_view<Char> b) {
    return a.view() == b;
  }
};

/// What format() makes of values. The text is checked as that of format().
template <class... Args>
constexpr text<char> with(hs::format_string<const Args &...> form,
                          const Args &...args) {
  text<char> all;
  char *const first = all.each;
  all.size =
      static_cast<hs::size_t>(hs::format_to(first, form, args...) - first);
  return all;
}
template <class... Args>
constexpr text<wchar_t> wide(hs::wformat_string<const Args &...> form,
                             const Args &...args) {
  text<wchar_t> all;
  wchar_t *const first = all.each;
  all.size =
      static_cast<hs::size_t>(hs::format_to(first, form, args...) - first);
  return all;
}

/// The words of the mistake that vformat() finds in a text, or "nothing".
template <class... Args>
hs::string mistake(hs::string_view form, const Args &...args) {
  try {
    static_cast<void>(hs::vformat(form, hs::make_format_args(args...)));
  } catch (const hs::format_error &error) {
    return error.what();
  }
  return "nothing";
}

} // namespace say

#endif
