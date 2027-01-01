#include "check.hpp"
#include "say.hpp"

#include <headstart/type_traits.hpp>

namespace {

/// What every formatter that is there can do, and none that isn't.
template <class T, class Char = char>
constexpr bool has_formatter =
    hs::is_default_constructible_v<hs::formatter<T, Char>> &&
    hs::is_copy_constructible_v<hs::formatter<T, Char>> &&
    hs::is_move_constructible_v<hs::formatter<T, Char>> &&
    hs::is_copy_assignable_v<hs::formatter<T, Char>> &&
    hs::is_move_assignable_v<hs::formatter<T, Char>>;
template <class T, class Char = char>
constexpr bool has_none =
    !hs::is_default_constructible_v<hs::formatter<T, Char>> &&
    !hs::is_copy_constructible_v<hs::formatter<T, Char>> &&
    !hs::is_move_constructible_v<hs::formatter<T, Char>> &&
    !hs::is_copy_assignable_v<hs::formatter<T, Char>> &&
    !hs::is_move_assignable_v<hs::formatter<T, Char>>;

template <class Formatter, class = void> constexpr bool escapes = false;
template <class Formatter>
constexpr bool escapes<
    Formatter,
    hs::void_t<decltype(hs::declval<Formatter &>().set_debug_format())>> = true;

struct unknown {};
enum old_enum { zero };
enum class new_enum { zero };

/// Is written like a text with "{:?}", whatever its field says.
template <class Text> struct quoted {
  Text text;
};

} // namespace

template <class Text> struct hs::formatter<quoted<Text>> {
  hs::formatter<Text> inner;
  constexpr auto parse(hs::format_parse_context &from) {
    const auto end = inner.parse(from);
    inner.set_debug_format();
    return end;
  }
  template <class Context>
  constexpr auto format(const quoted<Text> &value, Context &to) const {
    return inner.format(value.text, to);
  }
};

TEST(format, types_with_a_formatter) {
  static_assert(has_formatter<bool> && has_formatter<char>);
  static_assert(has_formatter<signed char> && has_formatter<unsigned char>);
  static_assert(has_formatter<short> && has_formatter<unsigned short>);
  static_assert(has_formatter<int> && has_formatter<unsigned>);
  static_assert(has_formatter<long> && has_formatter<unsigned long>);
  static_assert(has_formatter<long long> && has_formatter<unsigned long long>);
  static_assert(has_formatter<float> && has_formatter<double>);
  static_assert(has_formatter<long double>);
  static_assert(has_formatter<char *> && has_formatter<const char *>);
  static_assert(has_formatter<char[5]>);
  static_assert(has_formatter<hs::string> && has_formatter<hs::string_view>);
  static_assert(has_formatter<hs::nullptr_t> && has_formatter<void *>);
  static_assert(has_formatter<const void *>);
  static_assert(has_formatter<char, wchar_t> && has_formatter<int, wchar_t>);
  static_assert(has_formatter<wchar_t, wchar_t>);
  static_assert(has_formatter<const wchar_t *, wchar_t>);
  static_assert(has_formatter<wchar_t[5], wchar_t>);
  static_assert(has_formatter<hs::wstring, wchar_t>);
}

TEST(format, types_without_a_formatter) {
  static_assert(has_none<unknown> && has_none<int *> && has_none<void (*)()>);
  static_assert(has_none<old_enum> && has_none<new_enum>);
  static_assert(has_none<wchar_t> && has_none<char16_t> && has_none<char32_t>);
  static_assert(has_none<const wchar_t *> && has_none<hs::wstring>);
  static_assert(has_none<wchar_t[5]>);
  static_assert(has_none<char *, wchar_t> && has_none<const char *, wchar_t>);
  static_assert(has_none<char[5], wchar_t> && has_none<hs::string, wchar_t>);
  static_assert(has_none<hs::string_view, wchar_t>);
  // Nobody writes texts of other characters, so these have none either.
  static_assert(has_none<int, char16_t> && has_none<char32_t, char32_t>);
#ifdef __SIZEOF_INT128__
  __extension__ typedef __int128 large;
  static_assert(has_formatter<large, wchar_t> && has_none<large, char16_t>);
#endif
}

TEST(format, only_formatters_of_texts_can_escape) {
  static_assert(escapes<hs::formatter<char>>);
  static_assert(escapes<hs::formatter<char, wchar_t>>);
  static_assert(escapes<hs::formatter<wchar_t, wchar_t>>);
  static_assert(escapes<hs::formatter<char *>>);
  static_assert(escapes<hs::formatter<const char *>>);
  static_assert(escapes<hs::formatter<char[5]>>);
  static_assert(escapes<hs::formatter<hs::string>>);
  static_assert(escapes<hs::formatter<hs::wstring_view, wchar_t>>);
  static_assert(!escapes<hs::formatter<bool>>);
  static_assert(!escapes<hs::formatter<int>>);
  static_assert(!escapes<hs::formatter<unsigned long long>>);
  static_assert(!escapes<hs::formatter<double>>);
  static_assert(!escapes<hs::formatter<const void *>>);
  static_assert(!escapes<hs::formatter<unknown>>);
}
CONSTEXPR_TEST(format, escape_when_the_formatter_is_told_so) {
  const quoted<hs::string_view> text{"a\tb"};
  const quoted<char> letter{'\n'};
  CHECK_EQ(say::with("{} {:>8} {}", text, text, letter),
           "\"a\\tb\"   \"a\\tb\" '\\n'");
  CHECK_EQ(say::with("{:.3}", text), "\"a\\");
}

CONSTEXPR_TEST(format, parse_by_hand) {
  hs::formatter<int> written_by;
  hs::format_parse_context all("05}rest");
  const auto end = written_by.parse(all);
  CHECK(end == all.begin());
  CHECK_EQ(*end, '}');
  CHECK_EQ(all.end() - end, 5);
}
CONSTEXPR_TEST(format, parse_to_the_end) {
  hs::formatter<double> written_by;
  hs::format_parse_context all(".3f");
  CHECK(written_by.parse(all) == all.end());
  hs::format_parse_context none("");
  CHECK(written_by.parse(none) == none.end());
}
