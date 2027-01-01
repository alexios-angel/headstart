#include "check.hpp"
#include "cluster_cases.hpp"

#include <headstart/detail/format_unicode.hpp>

namespace hs = headstart;

namespace {

/// Whether a text begins with this character, and it has so many units.
template <class Char, hs::size_t N>
constexpr bool begins_with(const Char (&text)[N], unsigned code, int units) {
  const hs::detail::letter_read letter =
      hs::detail::read_letter(text, text + N - 1);
  return letter.good && letter.code == code && letter.units == units;
}
/// Whether the first unit of a text belongs to no character.
template <class Char, hs::size_t N>
constexpr bool begins_badly(const Char (&text)[N]) {
  const hs::detail::letter_read letter =
      hs::detail::read_letter(text, text + N - 1);
  return !letter.good && letter.units == 1;
}
/// Whether so many units of a text fit into `most` columns, and fill `width`.
template <class Char, hs::size_t N>
constexpr bool fits(const Char (&text)[N], hs::size_t most, hs::size_t size,
                    hs::size_t width) {
  const hs::detail::text_measure all =
      hs::detail::measure_text(text, N - 1, most);
  return all.size == size && all.width == width;
}

} // namespace

CONSTEXPR_TEST(format, characters_of_utf_8) {
  CHECK(begins_with("A", 'A', 1));
  CHECK(begins_with("\x7f", 0x7f, 1));
  CHECK(begins_with("\xc2\x80", 0x80, 2));
  CHECK(begins_with("\xdf\xbf", 0x7ff, 2));
  CHECK(begins_with("\xe0\xa0\x80", 0x800, 3));
  CHECK(begins_with("\xed\x9f\xbf", 0xd7ff, 3));
  CHECK(begins_with("\xee\x80\x80", 0xe000, 3));
  CHECK(begins_with("\xf0\x90\x80\x80", 0x10000, 4));
  CHECK(begins_with("\xf4\x8f\xbf\xbf", 0x10ffff, 4));
}

CONSTEXPR_TEST(format, broken_utf_8) {
  CHECK(begins_badly("\x80"));
  CHECK(begins_badly("\xff"));
  CHECK(begins_badly("\xc3"));
  CHECK(begins_badly("\xc3("));
  CHECK(begins_badly("\xe2\x82"));
  CHECK(begins_badly("\xe2(\xac"));
  // Longer than it has to be, a half of UTF-16, and more than there is.
  CHECK(begins_badly("\xc1\xbf"));
  CHECK(begins_badly("\xe0\x9f\xbf"));
  CHECK(begins_badly("\xf0\x8f\xbf\xbf"));
  CHECK(begins_badly("\xed\xa0\x80"));
  CHECK(begins_badly("\xf4\x90\x80\x80"));
  CHECK(begins_badly("\xf5\x80\x80\x80"));
}

CONSTEXPR_TEST(format, character_that_the_end_cuts) {
  const auto is_cut = [](const auto *text, int units) {
    const hs::detail::letter_read letter =
        hs::detail::read_letter(text, text + units);
    return !letter.good && letter.units == 1;
  };
  CHECK(is_cut("\xc3\xa4", 1));
  CHECK(is_cut("\xe2\x82\xac", 2));
  CHECK(is_cut("\xf0\x9f\x98\x80", 3));
  CHECK(is_cut(u"\xd83d\xde00", 1));
}

CONSTEXPR_TEST(format, characters_of_utf_16_and_utf_32) {
  CHECK(begins_with(u"\x20ac", 0x20ac, 1));
  CHECK(begins_with(u"\xd83d\xde00", 0x1f600, 2));
  CHECK(begins_badly(u"\xd83d"));
  CHECK(begins_badly(u"\xd83dx"));
  CHECK(begins_badly(u"\xde00\xd83d"));
  CHECK(begins_badly(u"\xde00\xde00"));
  CHECK(begins_with(U"\x1f600", 0x1f600, 1));
  CHECK(begins_badly(U"\xd83d"));
  CHECK(begins_badly(U"\x110000"));
}

CONSTEXPR_TEST(format, columns_of_ascii) {
  CHECK(fits("", 9, 0, 0));
  CHECK(fits("text", 9, 4, 4));
  CHECK(fits("text", 4, 4, 4));
  CHECK(fits("text", 3, 3, 3));
  CHECK(fits("text", 0, 0, 0));
}

CONSTEXPR_TEST(format, columns_of_clusters) {
  // An accent on the last letter that fits belongs to it.
  CHECK(fits("xe\xcc\x81y", 9, 5, 3));
  CHECK(fits("xe\xcc\x81y", 2, 4, 2));
  CHECK(fits("xe\xcc\x81y", 1, 1, 1));
  // A wide character that doesn't fit stays out.
  CHECK(fits("\xe4\xb8\xad\xe4\xb8\xad", 4, 6, 4));
  CHECK(fits("\xe4\xb8\xad\xe4\xb8\xad", 3, 3, 2));
  CHECK(fits("\xe4\xb8\xad\xe4\xb8\xad", 1, 0, 0));
  CHECK(fits("a\r\nb", 2, 3, 2));
  CHECK(fits("a\n\rb", 2, 2, 2));
}

/// The number of clusters, which would be the width of narrow characters.
constexpr int count_clusters(const cluster_case &each) {
  hs::detail::cluster_reader clusters;
  int count = 0;
  char32_t last = 0;
  for (int i = 0; i < each.size; ++i) {
    const char32_t letter = each.text[i];
    const bool joined = clusters.joins(
        hs::detail::find_letter_kind(static_cast<unsigned>(letter)).part);
    count += joined || (last == '\r' && letter == '\n') ? 0 : 1;
    last = letter;
  }
  return count;
}
// Too many for a constant.
TEST(format, clusters_of_unicodes_own_test) {
  for (const cluster_case &each : cluster_cases) {
    CHECK_EQ(count_clusters(each), each.clusters);
  }
}
