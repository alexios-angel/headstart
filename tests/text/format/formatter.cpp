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

struct unknown {};
enum old_enum { zero };
enum class new_enum { zero };

} // namespace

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
