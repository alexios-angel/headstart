// Who asks, who sees it, and which functions run, all in one thread.
#include "check.hpp"

#include <headstart/stop_token.hpp>

namespace hs = headstart;

namespace {

/// Counts how often it runs.
struct counter {
  int *times;
  constexpr void operator()() const noexcept { ++*times; }
};

} // namespace

CONSTEXPR_20_TEST(stop_token, hears_nobody_at_first) {
  const hs::stop_token token;
  CHECK(!token.stop_requested() && !token.stop_possible());
  hs::stop_source silent(hs::nostopstate);
  CHECK(!silent.stop_requested() && !silent.stop_possible());
  CHECK(!silent.request_stop());
  CHECK(silent.get_token() == token);
  int times = 0;
  hs::stop_callback<counter> never(token, counter{&times});
  CHECK_EQ(times, 0);
}

CONSTEXPR_20_TEST(stop_source, asks_once) {
  hs::stop_source source;
  const hs::stop_token token = source.get_token();
  CHECK(source.stop_possible() && token.stop_possible());
  CHECK(!source.stop_requested() && !token.stop_requested());
  CHECK(source.request_stop());
  CHECK(source.stop_requested() && token.stop_requested());
  CHECK(!source.request_stop());
  CHECK(source.stop_possible() && token.stop_possible());
}

CONSTEXPR_20_TEST(stop_token, knows_when_nobody_can_ask_any_more) {
  hs::stop_token token;
  {
    const hs::stop_source first;
    token = first.get_token();
    {
      const hs::stop_source second(first);
      CHECK(second == first && token.stop_possible());
    }
    CHECK(token.stop_possible());
  }
  CHECK(!token.stop_possible() && !token.stop_requested());
  {
    hs::stop_source source;
    token = source.get_token();
    source.request_stop();
  }
  CHECK(token.stop_possible() && token.stop_requested());
}

CONSTEXPR_20_TEST(stop_source, can_be_copied_moved_and_swapped) {
  hs::stop_source a;
  hs::stop_source b;
  const hs::stop_token of_a = a.get_token();
  CHECK(a != b && of_a != b.get_token());
  hs::stop_source copy(b);
  copy = a;
  CHECK(copy == a && copy.get_token() == of_a);
  hs::stop_source moved(static_cast<hs::stop_source &&>(copy));
  CHECK(moved == a && !copy.stop_possible());
  copy = static_cast<hs::stop_source &&>(moved);
  CHECK(copy == a && !moved.stop_possible());
  swap(a, b);
  CHECK(b == copy && b.get_token() == of_a);
  a.swap(b);
  CHECK(a == copy);
  // Three sources came and went, and the last one still counts.
  copy = hs::stop_source(hs::nostopstate);
  CHECK(of_a.stop_possible());
  a = b;
  CHECK(!of_a.stop_possible());
}

CONSTEXPR_20_TEST(stop_token, can_be_copied_moved_and_swapped) {
  hs::stop_source source;
  hs::stop_token token = source.get_token();
  hs::stop_token copy(token);
  CHECK(copy == token);
  hs::stop_token moved(static_cast<hs::stop_token &&>(copy));
  CHECK(moved == token && !copy.stop_possible());
  swap(moved, copy);
  CHECK(copy == token && moved == hs::stop_token());
  moved.swap(copy);
  copy = moved;
  source.request_stop();
  CHECK(copy.stop_requested() && moved.stop_requested());
}

CONSTEXPR_20_TEST(stop_callback, runs_once_when_somebody_asks) {
  int first = 0;
  int second = 0;
  int late = 0;
  hs::stop_source source;
  const hs::stop_token token = source.get_token();
  hs::stop_callback one(source.get_token(), counter{&first});
  hs::stop_callback two(token, counter{&second});
  CHECK(first == 0 && second == 0);
  source.request_stop();
  CHECK(first == 1 && second == 1);
  source.request_stop();
  CHECK(first == 1 && second == 1);
  hs::stop_callback three(token, counter{&late});
  CHECK_EQ(late, 1);
}

// The list changes a callback that is const, too. GCC before 13 and clang 11
// can't do that in a constant.
#if (HEADSTART_GCC && HEADSTART_GCC < 13) ||                                   \
    (defined(__clang__) && __clang_major__ < 12)
TEST(stop_callback, may_be_const) {
#else
CONSTEXPR_20_TEST(stop_callback, may_be_const) {
#endif
  int times = 0;
  hs::stop_source source;
  const hs::stop_callback one(source.get_token(), counter{&times});
  const hs::stop_callback two(source.get_token(), counter{&times});
  source.request_stop();
  CHECK_EQ(times, 2);
}

/// Three functions wait, and one of them goes before somebody asks.
HEADSTART_CONSTEXPR20 bool leaves(int which) {
  int times[3] = {};
  hs::stop_source source;
  using callback = hs::stop_callback<counter>;
  callback *all[3] = {};
  for (int i = 0; i < 3; ++i) {
    all[i] = new callback(source.get_token(), counter{times + i});
  }
  delete all[which];
  source.request_stop();
  bool good = true;
  for (int i = 0; i < 3; ++i) {
    good = good && times[i] == (i == which ? 0 : 1);
    if (i != which) {
      delete all[i];
    }
  }
  return good;
}
// In a constant GCC 11 doesn't find the way from a base back to an object that
// was made by new, and Visual Studio makes such an object in another place and
// copies it from there. See docs/not-constexpr.md.
#if HEADSTART_GCC == 11 || HEADSTART_MSVC
TEST(stop_callback, goes_from_any_place) {
#else
CONSTEXPR_20_TEST(stop_callback, goes_from_any_place) {
#endif
  CHECK(leaves(0));
  CHECK(leaves(1));
  CHECK(leaves(2));
}

namespace {

/// Ends the callback that it belongs to, and the source that has asked.
struct last_one {
  hs::stop_callback<last_one> **mine;
  hs::stop_source **source;
  int *times;
  HEADSTART_CONSTEXPR20 void operator()() const noexcept {
    ++*times;
    delete *source;
    delete *mine;
  }
};

/// Asks once more, and gives the same token another function.
struct curious {
  hs::stop_source *source;
  int *times;
  HEADSTART_CONSTEXPR20 void operator()() const noexcept {
    *times += source->stop_requested() && !source->request_stop() ? 1 : 10;
    hs::stop_callback<counter> inner(source->get_token(), counter{times});
  }
};

} // namespace

#if HEADSTART_GCC == 11 || HEADSTART_MSVC // As above.
TEST(stop_callback, may_end_itself_and_the_source) {
#else
CONSTEXPR_20_TEST(stop_callback, may_end_itself_and_the_source) {
#endif
  int times = 0;
  hs::stop_callback<last_one> *callback = nullptr;
  auto *source = new hs::stop_source;
  callback = new hs::stop_callback<last_one>(
      source->get_token(), last_one{&callback, &source, &times});
  source->request_stop();
  CHECK_EQ(times, 1);
}
CONSTEXPR_20_TEST(stop_callback, may_use_the_same_source) {
  int times = 0;
  hs::stop_source source;
  hs::stop_callback asks(source.get_token(), curious{&source, &times});
  source.request_stop();
  CHECK_EQ(times, 2);
}

// The function can belong to somebody else.
CONSTEXPR_20_TEST(stop_callback, takes_a_reference) {
  int times = 0;
  hs::stop_source source;
  counter function{&times};
  hs::stop_callback<counter &> refers(source.get_token(), function);
  int others = 0;
  function.times = &others;
  source.request_stop();
  CHECK(times == 0 && others == 1);
}
