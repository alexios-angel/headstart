#include "check.hpp"

#include <headstart/detail/text_sink.hpp>
#include <headstart/iterator.hpp>
#include <headstart/string.hpp>

namespace hs = headstart;

namespace {

/// An iterator that can only be written through.
struct writer {
  using iterator_category = hs::output_iterator_tag;
  using value_type = void;
  using difference_type = hs::ptrdiff_t;
  using pointer = void;
  using reference = void;

  constexpr writer &operator*() { return *this; }
  constexpr writer &operator++() { return *this; }
  constexpr writer operator++(int) { return *this; }
  constexpr writer &operator=(char letter) {
    *at++ = letter;
    return *this;
  }
  char *at;
};

/// Writes 401 characters in every way that there is, which is more than any
/// buffer takes.
constexpr void write_all_ways(hs::detail::text_sink<char> &to) {
  to.append(300, 'a');
  to.append(0, 'x');
  for (int i = 0; i < 20; ++i) {
    to.append("12345", 5);
  }
  to.append("x", 0);
  to.push_back('z');
}
constexpr char written(hs::size_t i) {
  return i < 300 ? 'a' : i < 400 ? static_cast<char>('1' + i % 5) : 'z';
}
/// Whether the first characters are those, and the others are still 0.
constexpr bool has_first(const char *text, hs::size_t size, hs::size_t all) {
  bool good = true;
  for (hs::size_t i = 0; i < all; ++i) {
    good = good && text[i] == (i < size ? written(i) : '\0');
  }
  return good;
}

} // namespace

CONSTEXPR_TEST(format, sink_into_memory) {
  char text[500]{};
  char *const first = text;
  hs::detail::sink_to<char, char *> all(first);
  write_all_ways(all.get());
  CHECK_EQ(all.count(), 401u);
  CHECK(all.finish() == first + 401);
  CHECK(has_first(first, 401, 500));
}

CONSTEXPR_TEST(format, sink_into_little_memory) {
  for (const hs::size_t most : {0U, 1U, 299U, 300U, 303U, 400U, 401U}) {
    char text[500]{};
    char *const first = text;
    hs::detail::sink_to<char, char *> all(first, most);
    write_all_ways(all.get());
    CHECK_EQ(all.count(), 401u);
    CHECK(all.finish() == first + most);
    CHECK(has_first(first, most, 500));
  }
}

CONSTEXPR_TEST(format, sink_through_an_iterator) {
  for (const hs::size_t most : {0U, 1U, 255U, 256U, 257U, 400U, 401U, 999U}) {
    char text[500]{};
    hs::detail::sink_to<char, writer> all(writer{text}, most);
    write_all_ways(all.get());
    CHECK_EQ(all.count(), 401u);
    const hs::size_t size = most < 401 ? most : 401;
    CHECK(all.finish().at == text + size);
    CHECK(has_first(text, size, 500));
  }
}

CONSTEXPR_20_TEST(format, sink_into_a_string) {
  hs::string text;
  using out = hs::back_insert_iterator<hs::string>;
  hs::detail::sink_to<char, out> all(hs::back_inserter(text));
  write_all_ways(all.get());
  static_cast<void>(all.finish());
  CHECK_EQ(text.size(), 401u);
  CHECK(has_first(text.data(), 401, 401));
}

CONSTEXPR_TEST(format, sink_into_another_sink) {
  char text[500]{};
  char *const first = text;
  hs::detail::sink_to<char, char *> all(first);
  using out = hs::back_insert_iterator<hs::detail::text_sink<char>>;
  // It writes to the first one at once.
  hs::detail::sink_to<char, out> same(out(all.get()));
  CHECK(&same.get() == &all.get());
}

CONSTEXPR_TEST(format, sink_that_counts) {
  hs::detail::counting_sink<char> all;
  CHECK_EQ(all.finish(), 0u);
  write_all_ways(all);
  CHECK_EQ(all.finish(), 401u);
}

CONSTEXPR_TEST(format, sink_lends_its_memory) {
  char text[5]{};
  char *const first = text;
  hs::detail::sink_to<char, char *> all(first, 5);
  hs::detail::text_sink<char> &to = all.get();
  to.push_back('a');
  CHECK(!to.has_room(5) && to.has_room(4));
  CHECK(to.next_place() == first + 1);
  *to.next_place() = 'b';
  to.use(1);
  CHECK(all.finish() == first + 2);
  CHECK(text[0] == 'a' && text[1] == 'b' && text[2] == '\0');
}
