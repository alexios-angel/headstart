#include "check.hpp"
#include "say.hpp"

CONSTEXPR_TEST(format, formatted_size) {
  CHECK_EQ(hs::formatted_size(""), 0u);
  CHECK_EQ(hs::formatted_size("abc"), 3u);
  CHECK_EQ(hs::formatted_size("{} {:5} {:.2f}", 1, 2, 3.0), 12u);
  CHECK_EQ(hs::formatted_size("{:1000}{:1000}", 1, 2), 2000u);
  CHECK_EQ(hs::formatted_size(L"{}{}", 1, L"ab"), 3u);
}

// The size of an array can come from it, since a constant knows it.
constexpr hs::size_t fraction_size = hs::formatted_size("{}/{}", 3, 4);
CONSTEXPR_TEST(format, array_that_fits) {
  char text[fraction_size]{};
  char *const first = text;
  hs::format_to(first, "{}/{}", 3, 4);
  CHECK_EQ(hs::string_view(text, fraction_size), "3/4");
}
