// The same random operations as with std's string.
#include "check.hpp"
#include "same.hpp"

#include <headstart/string.hpp>

#include <string>

namespace hs = headstart;

template <> struct same::view_of<hs::string> {
  using type = hs::string_view;
};

// They only run, because std::string isn't constexpr in every version.
TEST(string, does_the_same_as_std) {
  CHECK_EQ((same::rows<same::string_driver, hs::string, std::string>(50000)),
           50000U);
}
#if HEADSTART_STANDARD >= 202002L
TEST(string, does_the_same_while_compiling) {
  CHECK_EQ((same::compiled_rows<same::string_driver, hs::string, std::string>(
               std::make_index_sequence<20>{})),
           100);
}
#endif

namespace {
/// Longer texts, also parts of the string itself, whose characters are in
/// `own`.
template <class String>
void change(String &text, const char *own, same::random &r) {
  const auto size = static_cast<unsigned>(text.size());
  const std::size_t from = r.below(size + 1);
  const std::size_t old = r.below(40);
  const std::size_t at = r.below(size + 1);
  const std::size_t count = r.below(size + 1 - static_cast<unsigned>(at));
  const String other(r.below(60), static_cast<char>('a' + r.below(26)));
  switch (r.below(10)) {
  case 0:
    text.replace(from, old, own + at, count);
    break;
  case 1:
    text.insert(from, own + at, count);
    break;
  case 2:
    text.append(own + at, count);
    break;
  case 3:
    text.assign(own + at, count);
    break;
  case 4:
    text.replace(from, old, other);
    break;
  case 5:
    text.insert(from, other);
    break;
  case 6:
    text = text + other;
    break;
  case 7:
    text = other + text.substr(at, count) + 'x';
    break;
  case 8:
    text.shrink_to_fit();
    break;
  default:
    text.erase(from, old);
  }
}

/// 50 changes of both, from one row of random numbers.
void change_both(unsigned seed) {
  same::random ours(seed);
  same::random theirs(seed);
  hs::string text;
  std::string same;
  for (int step = 0; step < 50; ++step) {
    change(text, text.data(), ours);
    // std gets parts of a copy. In Visual Studio its replace() writes beyond
    // its memory if the new text is a part of the old one that is replaced.
    const std::string copy = same;
    change(same, copy.data(), theirs);
    CHECK(text == hs::string_view(same.data(), same.size()));
    CHECK_EQ(text.c_str()[text.size()], '\0');
    if (text.size() > 500) {
      text.clear();
      same.clear();
    }
  }
}
} // namespace

TEST(string, does_the_same_with_longer_texts) {
  for (unsigned seed = 0; seed < 2000; ++seed) {
    change_both(seed);
  }
}
