#include "check.hpp"
#include "say.hpp"

#include <headstart/iterator.hpp>
#include <headstart/list.hpp>
#include <headstart/vector.hpp>

namespace {

/// An iterator that can only be written through.
struct upper_writer {
  using iterator_category = hs::output_iterator_tag;
  using value_type = void;
  using difference_type = hs::ptrdiff_t;
  using pointer = void;
  using reference = void;

  constexpr upper_writer &operator*() { return *this; }
  constexpr upper_writer &operator++() { return *this; }
  constexpr upper_writer operator++(int) { return *this; }
  constexpr upper_writer &operator=(char letter) {
    const bool is_lower = letter >= 'a' && letter <= 'z';
    *at++ = is_lower ? static_cast<char>(letter - 'a' + 'A') : letter;
    return *this;
  }
  char *at;
};

/// Whether a text goes into an array that ends right behind it. A constant
/// notices each step that is too far.
template <hs::size_t Size, class... Args>
constexpr bool fits(hs::format_string<const Args &...> form,
                    const Args &...args) {
  char text[Size]{};
  char *const first = text;
  return hs::format_to(first, form, args...) == first + Size &&
         hs::format_to_n(first, 1000, form, args...).out == first + Size;
}

} // namespace

CONSTEXPR_TEST(format, to_an_array) {
  char text[]{'.', '.', '.', '.', '.', '.'};
  char *const first = text;
  CHECK(hs::format_to(first, "{}-{}", 1, 23) == first + 4);
  CHECK_EQ(hs::string_view(text, 6), "1-23..");
}

CONSTEXPR_TEST(format, to_an_array_that_ends_behind_the_text) {
  CHECK(fits<2>("{{}}"));
  CHECK(fits<1>("{}", 7));
  CHECK(fits<2>("{}", -7));
  CHECK(fits<20>("{}", -9223372036854775807 - 1));
  CHECK(fits<4>("{:#x}", 42));
  CHECK(fits<6>("{:^6}", 42));
  CHECK(fits<3>("{}", 1.5));
  CHECK(fits<24>("{}", -1.2345678901234567e-100));
  CHECK(fits<9>("{:.3e}", 1.5));
  CHECK(fits<6>("{:06}", 1.5));
  CHECK(fits<8>("{}{}{}", "abc", 'd', true));
  CHECK(fits<5>("{:?}", "a\n"));
  CHECK(fits<3>("{}", nullptr));
}

CONSTEXPR_TEST(format, to_an_iterator_that_only_writes) {
  char text[400]{};
  const upper_writer end =
      hs::format_to(upper_writer{text}, "{}:{:>300}", "abc", 'x');
  CHECK_EQ(end.at - text, 304);
  CHECK_EQ(hs::string_view(text, 4), "ABC:");
  CHECK_EQ(text[303], 'X');
}

CONSTEXPR_20_TEST(format, to_containers) {
  hs::string string = "so: ";
  hs::format_to(hs::back_inserter(string), "{}-{}", 1, 2);
  CHECK_EQ(string, "so: 1-2");
  hs::vector<char> vector{'a'};
  hs::format_to(hs::back_inserter(vector), "{}{:>300}", 1, 2);
  CHECK_EQ(vector.size(), 302u);
  CHECK(vector[0] == 'a' && vector[1] == '1' && vector[301] == '2');
  hs::list<char> list;
  hs::format_to(hs::back_inserter(list), "{}{}", 1, 2);
  CHECK(list == (hs::list<char>{'1', '2'}));
}

CONSTEXPR_20_TEST(format, into_a_string) {
  hs::string text = "12345678";
  const auto end = hs::format_to(text.begin() + 1, "{}", "ab");
  CHECK(end == text.begin() + 3);
  CHECK_EQ(text, "1ab45678");
}

CONSTEXPR_TEST(format, vformat_to) {
  char text[20]{};
  char *const first = text;
  const int a = 5;
  char *const end = hs::vformat_to(first, "{:03}", hs::make_format_args(a));
  CHECK_EQ(hs::string_view(text, static_cast<hs::size_t>(end - first)), "005");
}
CONSTEXPR_20_TEST(format, vformat) {
  const int a = 5;
  const double b = 0.5;
  CHECK_EQ(hs::vformat("{:03} {}", hs::make_format_args(a, b)), "005 0.5");
}
