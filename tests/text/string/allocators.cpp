#include "../../containers/allocators.hpp"
#include "check.hpp"

#include <headstart/string.hpp>

namespace hs = headstart;

template <int Follows>
using numbered = hs::basic_string<char, hs::char_traits<char>,
                                  numbered_allocator<char, Follows>>;

namespace {
constexpr const char *letters = "abcdefghijklmnopqrstuvwxyz";
} // namespace

template <int Follows> HEADSTART_CONSTEXPR20 void assigns() {
  using alloc = numbered_allocator<char, Follows>;
  const numbered<Follows> from(letters, alloc(1));
  numbered<Follows> to("a text that isn't in the string", alloc(2));
  to = from;
  CHECK(to == from);
  CHECK_EQ(to.get_allocator().number, (Follows & copies) != 0 ? 1 : 2);

  numbered<Follows> source(letters, alloc(3));
  const char *const place = source.data();
  to = static_cast<numbered<Follows> &&>(source);
  CHECK(to == from);
  CHECK_EQ(to.data() == place, (Follows & moves) != 0);
  CHECK_EQ(to.get_allocator().number, (Follows & moves) != 0    ? 3
                                      : (Follows & copies) != 0 ? 1
                                                                : 2);
  // With the same number, memory can go from one to the other in any case.
  numbered<Follows> other("another text of more than 15", to.get_allocator());
  const char *const other_place = other.data();
  to = static_cast<numbered<Follows> &&>(other);
  CHECK(to.data() == other_place);
}
CONSTEXPR_20_TEST(string, assigns_with_its_allocator) {
  assigns<never>();
  assigns<copies>();
  assigns<moves>();
  assigns<copies | moves>();
}

CONSTEXPR_20_TEST(string, exchanges_its_allocator) {
  using alloc = numbered_allocator<char, swaps>;
  numbered<swaps> a(letters, alloc(1));
  numbered<swaps> b("b", alloc(2));
  swap(a, b);
  CHECK_EQ(a.get_allocator().number, 2);
  CHECK_EQ(b.get_allocator().number, 1);
  CHECK_EQ(b.size(), 26U);
}

CONSTEXPR_20_TEST(string, is_made_with_an_allocator) {
  using alloc = numbered_allocator<char>;
  numbered<never> first(letters, alloc(1));
  const numbered<never> copy(first);
  CHECK_EQ(copy.get_allocator().number, 1);
  const numbered<never> other(first, alloc(2));
  CHECK_EQ(other.get_allocator().number, 2);
  CHECK(other == first);
  const char *const place = first.data();
  numbered<never> moved(static_cast<numbered<never> &&>(first), alloc(1));
  CHECK(moved.data() == place);
  const numbered<never> away(static_cast<numbered<never> &&>(moved), alloc(3));
  CHECK(away.data() != place);
  CHECK(away == copy);
  const numbered<never> none(alloc(4));
  CHECK_EQ(none.get_allocator().number, 4);
  const numbered<never> three(3, 'x', alloc(5));
  CHECK(three == "xxx");
  const numbered<never> part(copy, 23, alloc(6));
  CHECK(part == "xyz");
  CHECK_EQ((copy + "!").get_allocator().number, 1);
  CHECK_EQ(("!" + other).get_allocator().number, 2);
  CHECK_EQ((copy + other).get_allocator().number, 1);
}

/// An allocator that counts its blocks, and has none when `left` is used up.
struct blocks {
  int living = 0;
  int made = 0;
  int left = 1000;
};
struct no_more {};
template <class T> struct counting_allocator {
  using value_type = T;
  blocks *seen;

  constexpr explicit counting_allocator(blocks &in) : seen(&in) {}
  [[nodiscard]] constexpr T *allocate(hs::size_t count) {
    if (seen->left == 0) {
      fail();
    }
    --seen->left;
    ++seen->living;
    ++seen->made;
    return hs::allocator<T>().allocate(count);
  }
  constexpr void deallocate(T *place, hs::size_t count) {
    --seen->living;
    hs::allocator<T>().deallocate(place, count);
  }
  [[noreturn]] static void fail() {
#if HEADSTART_EXCEPTIONS
    throw no_more();
#else
    HEADSTART_ABORT("no more blocks");
#endif
  }
  friend constexpr bool operator==(const counting_allocator &a,
                                   const counting_allocator &b) {
    return a.seen == b.seen;
  }
  friend constexpr bool operator!=(const counting_allocator &a,
                                   const counting_allocator &b) {
    return a.seen != b.seen;
  }
};
using counted =
    hs::basic_string<char, hs::char_traits<char>, counting_allocator<char>>;

CONSTEXPR_20_TEST(string, asks_for_little_memory) {
  blocks all;
  const counting_allocator<char> alloc(all);
  {
    counted text(alloc);
    text.append(15, 'x');
    counted copy = text;
    CHECK_EQ(all.made, 0); // 15 characters are in the string itself.
    text.push_back('x');
    CHECK_EQ(all.made, 1);
    for (int i = 0; i < 1000; ++i) {
      text.push_back('x');
    }
    CHECK_EQ(all.made, 6); // of 31, 63, 127, 255, 511 and 1023 characters
    CHECK_EQ(all.living, 1);
    copy = static_cast<counted &&>(text);
    CHECK_EQ(all.made, 6);
    const counted sum = static_cast<counted &&>(copy) + "x" + 'x';
    CHECK_EQ(all.made, 6);
    CHECK_EQ(sum.size(), 1018U);
  }
  CHECK_EQ(all.living, 0);
}

#if HEADSTART_EXCEPTIONS
// They only run, because an exception in a constant is an error.
namespace {
template <class Action> bool finds_no_memory(counted &text, Action action) {
  try {
    action(text);
  } catch (const no_more &) {
    return true;
  }
  return false;
}
/// Whether a text of this length is as before when an action has no memory.
template <class Action> void fails_with(hs::size_t size, Action action) {
  blocks all;
  const hs::string_view before(letters, size);
  counted text(before, counting_allocator<char>(all));
  all.left = 0;
  CHECK(finds_no_memory(text, action));
  CHECK(text == before);
  CHECK_EQ(all.living, size > 15 ? 1 : 0);
}
template <class Action> void fails_well(Action action) {
  fails_with(3, action);
  fails_with(26, action);
}
} // namespace

TEST(string, is_as_before_when_there_is_no_memory) {
  fails_well([](auto &text) { text.append(100, 'x'); });
  fails_well(
      [](auto &text) { text.append("a text that isn't in the string"); });
  fails_well([](auto &text) { text.resize(100); });
  fails_well([](auto &text) { text.reserve(100); });
  fails_well([](auto &text) { text.insert(1, 100, 'x'); });
  fails_well([](auto &text) { text.replace(1, 1, 100, 'x'); });
  fails_well([](auto &text) { text.assign(100, 'x'); });
  fails_well(
      [](auto &text) { text = "a text that is longer than 31 letters"; });
}
namespace {
/// 26 times an x, but number 20 can't be read.
template <class Kind> struct unreadable {
  using iterator_category = Kind;
  using value_type = char;
  using difference_type = hs::ptrdiff_t;
  using pointer = void;
  using reference = char;

  int at = 0;

  char operator*() const {
    if (at == 20) {
      throw no_more();
    }
    return 'x';
  }
  unreadable &operator++() {
    ++at;
    return *this;
  }
  unreadable operator++(int) {
    const unreadable old = *this;
    ++at;
    return old;
  }
  friend bool operator==(unreadable a, unreadable b) { return a.at == b.at; }
  friend bool operator!=(unreadable a, unreadable b) { return a.at != b.at; }
};
template <class Kind> struct unreadable_range {
  unreadable<Kind> begin() const { return {}; }
  unreadable<Kind> end() const { return {26}; }
};
template <class Make> void gives_its_block_back(Make make) {
  blocks all;
  bool thrown = false;
  try {
    make(counting_allocator<char>(all));
  } catch (const no_more &) {
    thrown = true;
  }
  CHECK(thrown);
  CHECK_EQ(all.made, 1);
  CHECK_EQ(all.living, 0);
}
template <class Kind> void gives_its_block_back_for() {
  const unreadable_range<Kind> range{};
  gives_its_block_back([&](const auto &alloc) {
    const counted text(range.begin(), range.end(), alloc);
  });
  gives_its_block_back([&](const auto &alloc) {
    const counted text(hs::from_range, range, alloc);
  });
}
} // namespace

TEST(string, gives_its_block_back_when_an_iterator_throws) {
  gives_its_block_back_for<hs::input_iterator_tag>();
  gives_its_block_back_for<hs::forward_iterator_tag>();
}
// A copy needs the memory of the other one's allocator.
TEST(string, is_as_before_when_a_copy_with_its_allocator_fails) {
  using copied = hs::basic_string<char, hs::char_traits<char>,
                                  numbered_allocator<char, copies>>;
  using alloc = numbered_allocator<char, copies>;
  const copied from(letters, alloc(1));
  copied text("a text that isn't in the string", alloc(2));
  numbered_failure = 1;
  bool thrown = false;
  try {
    text = from;
  } catch (const no_memory &) {
    thrown = true;
  }
  numbered_failure = 0;
  CHECK(thrown);
  CHECK(text == "a text that isn't in the string");
  CHECK_EQ(text.get_allocator().number, 2);
}
#endif
