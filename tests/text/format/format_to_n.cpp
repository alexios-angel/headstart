#include "check.hpp"
#include "say.hpp"

#include <headstart/iterator.hpp>
#include <headstart/list.hpp>

CONSTEXPR_TEST(format, to_n_characters) {
  char text[]{'.', '.', '.', '.', '.', '.'};
  char *const first = text;
  const auto all = hs::format_to_n(first, 4, "{}-{}", 12, 345);
  CHECK(all.out == first + 4);
  CHECK_EQ(all.size, 6);
  CHECK_EQ(hs::string_view(text, 6), "12-3..");
}

CONSTEXPR_TEST(format, to_more_than_enough_characters) {
  char text[]{'.', '.', '.', '.', '.', '.'};
  char *const first = text;
  const auto all = hs::format_to_n(first, 6, "{}-{}", 1, 2);
  CHECK(all.out == first + 3);
  CHECK_EQ(all.size, 3);
  CHECK_EQ(hs::string_view(text, 6), "1-2...");
  const auto exact = hs::format_to_n(first, 3, "{}+{}", 3, 4);
  CHECK(exact.out == first + 3);
  CHECK_EQ(hs::string_view(text, 6), "3+4...");
}

CONSTEXPR_TEST(format, to_no_characters) {
  char text[]{'.', '.'};
  char *const first = text;
  const auto none = hs::format_to_n(first, 0, "{}", 123);
  CHECK(none.out == first);
  CHECK_EQ(none.size, 3);
  const auto negative = hs::format_to_n(first, -1, "{}", 123);
  CHECK(negative.out == first);
  CHECK_EQ(negative.size, 3);
  CHECK_EQ(hs::string_view(text, 2), "..");
}

CONSTEXPR_TEST(format, to_n_of_many_characters) {
  char text[200]{};
  char *const first = text;
  const auto all = hs::format_to_n(first, 200, "{:>1000}{}", 1, 2);
  CHECK(all.out == first + 200);
  CHECK_EQ(all.size, 1001);
  CHECK_EQ(text[199], ' ');
}

CONSTEXPR_20_TEST(format, to_n_characters_of_containers) {
  hs::string string = "so: ";
  auto all = hs::format_to_n(hs::back_inserter(string), 3, "{}", 12345);
  CHECK_EQ(all.size, 5);
  CHECK_EQ(string, "so: 123");
  all = hs::format_to_n(all.out, 300, "{:>400}", 12345);
  CHECK_EQ(all.size, 400);
  CHECK_EQ(string, "so: 123" + hs::string(300, ' '));
  hs::list<char> list;
  hs::format_to_n(hs::back_inserter(list), 1, "{}", 12);
  CHECK(list == (hs::list<char>{'1'}));
}

CONSTEXPR_TEST(format, result_of_to_n_in_two_names) {
  char text[4]{};
  char *const first = text;
  const auto [out, size] = hs::format_to_n(first, 2, "{}", 123);
  CHECK(out == first + 2);
  CHECK_EQ(size, 3);
}
