#include "check.hpp"
#include "say.hpp"

CONSTEXPR_20_TEST(format, text_known_only_at_run_time) {
  const hs::string text = "{}-{}";
  CHECK_EQ(hs::format(hs::dynamic_format(text), 1, 2), "1-2");
  CHECK_EQ(hs::format(hs::dynamic_format(L"{}"), 1), L"1");
  CHECK_EQ(hs::formatted_size(hs::dynamic_format("{:4}"), 1), 4u);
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
