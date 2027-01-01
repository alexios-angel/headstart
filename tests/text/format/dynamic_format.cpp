#include "check.hpp"
#include "say.hpp"

#include <headstart/type_traits.hpp>

CONSTEXPR_20_TEST(format, text_known_only_at_run_time) {
  const hs::string text = "{}-{}";
  CHECK_EQ(hs::format(hs::dynamic_format(text), 1, 2), "1-2");
  CHECK_EQ(hs::format(hs::dynamic_format(L"{}"), 1), L"1");
  CHECK_EQ(hs::formatted_size(hs::dynamic_format("{:4}"), 1), 4u);
}

// It only points to a text. Who could keep it might use it when that is gone.
template <class Char>
constexpr bool is_for_one_call(hs::basic_string_view<Char> text) {
  using kept = decltype(hs::dynamic_format(text));
  return hs::is_convertible_v<hs::basic_string_view<Char>, kept> &&
         hs::is_nothrow_constructible_v<kept, hs::basic_string_view<Char>> &&
         !hs::is_copy_constructible_v<kept> &&
         !hs::is_move_constructible_v<kept> &&
         !hs::is_copy_assignable_v<kept> && !hs::is_move_assignable_v<kept>;
}
TEST(format, nobody_can_keep_a_text_for_later) {
  static_assert(is_for_one_call(hs::string_view()));
  static_assert(is_for_one_call(hs::wstring_view()));
}

TEST(format, wrong_text_at_run_time) {
  bool thrown = false;
  try {
    static_cast<void>(hs::format(hs::dynamic_format("{:s}"), 1));
  } catch (const hs::format_error &) {
    thrown = true;
  }
  CHECK(thrown);
}

CONSTEXPR_TEST(format, format_string) {
  constexpr hs::format_string<int> text = "{:3}";
  CHECK_EQ(text.get(), "{:3}");
  constexpr hs::wformat_string<int> wide = L"{:3}";
  CHECK_EQ(wide.get(), L"{:3}");
  constexpr hs::string_view view = "{}";
  constexpr hs::format_string<int> from_view = view;
  CHECK_EQ(from_view.get(), "{}");
}
