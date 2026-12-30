#ifndef HEADSTART_TESTS_CONTAINERS_FLATS_HPP
#define HEADSTART_TESTS_CONTAINERS_FLATS_HPP

/// \file
/// What the tests of all flat containers share.

#include "sorted.hpp"

#include <headstart/compare.hpp>
#include <headstart/flat_map.hpp>
#include <headstart/flat_set.hpp>

#include <memory> // Rows of what can't be made of nothing need it in a constant.

/// A test of functions that take a container by value. clang 11 can't do that
/// in a constant, see docs/not-constexpr.md.
#if HEADSTART_CLANG_11
#define BY_VALUE_TEST(area, name) TEST(area, name)
#else
#define BY_VALUE_TEST(area, name) CONSTEXPR_20_TEST(area, name)
#endif

/// Calls a function with each kind of flat container. It gets a reference,
/// because clang 11 forgets in a constant what a function does to a parameter.
template <class Test> HEADSTART_CONSTEXPR20 void with_each_flat(Test test) {
  headstart::flat_set<int> set;
  headstart::flat_multiset<int> multiset;
  headstart::flat_map<int, int> map;
  headstart::flat_multimap<int, int> multimap;
  test(set);
  test(multiset);
  test(map);
  test(multimap);
}

/// What says to a container that elements are sorted.
template <class C> constexpr auto sorted_tag() {
  if constexpr (once_or_many<C>(1, 2) == 1) {
    return headstart::sorted_unique;
  } else {
    return headstart::sorted_equivalent;
  }
}

/// A comparison that counts how often it is asked.
struct counting {
  int *asked;
  constexpr bool operator()(int a, int b) const {
    ++*asked;
    return a < b;
  }
};

/// A container that has no more than a flat one needs.
template <class T> class plain {
public:
  using value_type = T;
  using reference = T &;
  using const_reference = const T &;
  using iterator = T *;
  using const_iterator = const T *;
  using difference_type = int;
  using size_type = unsigned;

  constexpr plain() = default;
  [[nodiscard]] constexpr iterator begin() { return row_; }
  [[nodiscard]] constexpr const_iterator begin() const { return row_; }
  [[nodiscard]] constexpr iterator end() { return row_ + count_; }
  [[nodiscard]] constexpr const_iterator end() const { return row_ + count_; }
  [[nodiscard]] constexpr size_type size() const { return count_; }
  [[nodiscard]] constexpr size_type max_size() const { return 30; }
  constexpr iterator insert(const_iterator where, T value) {
    const auto at = where - row_;
    for (auto i = static_cast<int>(count_); i != at; --i) {
      row_[i] = row_[i - 1];
    }
    ++count_;
    row_[at] = value;
    return row_ + at;
  }
  template <class It>
  constexpr iterator insert(const_iterator where, It first, It last) {
    const auto at = where - row_;
    for (auto to = at; first != last; ++first, ++to) {
      insert(row_ + to, *first);
    }
    return row_ + at;
  }
  constexpr iterator erase(const_iterator first, const_iterator last) {
    const auto at = first - row_;
    const auto step = last - first;
    count_ -= static_cast<unsigned>(step);
    for (auto i = at; i != static_cast<int>(count_); ++i) {
      row_[i] = row_[i + step];
    }
    return row_ + at;
  }
  constexpr void clear() { count_ = 0; }

private:
  T row_[30] = {};
  unsigned count_ = 0;
};

/// Does with an empty container what each of them has to do.
template <class C> HEADSTART_CONSTEXPR20 void does_its_work() {
  C all;
  adds_elements(all);
  takes_elements_away(all);
  takes_a_row_away(all);
  takes_a_key_of_its_own(all);
  all.clear();
  finds_each_key(all, 4);
  takes_away_what_passes_a_test(all);
  compares_all(all);
}

/// Nothing is in a container after a move, even if a move of the containers
/// inside leaves elements there.
template <class C> HEADSTART_CONSTEXPR20 void leaves_nothing_behind() {
  C a{element<C>(1), element<C>(2)};
  C b(static_cast<C &&>(a));
  CHECK_EQ(digits(a), 0); // NOLINT(bugprone-use-after-move)
  CHECK_EQ(digits(b), 12);
  a = static_cast<C &&>(b);
  CHECK_EQ(digits(a), 12);
  CHECK_EQ(digits(b), 0); // NOLINT(bugprone-use-after-move)
  static_cast<void>(static_cast<C &&>(a).extract());
  CHECK_EQ(digits(a), 0); // NOLINT(bugprone-use-after-move)
}

#if HEADSTART_EXCEPTIONS
/// A vector as somebody else may write one: it changes numbers before it fails.
struct clumsy : headstart::vector<int> {
  using row = headstart::vector<int>;
  static inline int steps = -1; // One fails after so many, or none does.

  using row::row;
  clumsy() = default;
  clumsy(const clumsy &) = default;
  clumsy(clumsy &&other) : row(static_cast<row &&>(other)) { fail(other); }
  clumsy &operator=(const clumsy &other) {
    row::operator=(other);
    fail(*this);
    return *this;
  }
  clumsy &operator=(clumsy &&other) {
    row::operator=(static_cast<row &&>(other));
    fail(*this, other);
    return *this;
  }
  ~clumsy() = default;
  template <class... Args>
  iterator insert(const_iterator where, Args &&...args) {
    fail(*this);
    return row::insert(where, static_cast<Args &&>(args)...);
  }
  iterator erase(const_iterator first, const_iterator last) {
    fail(*this);
    return row::erase(first, last);
  }

private:
  template <class... Rows> static void fail(Rows &...rows) {
    if (steps == 0) {
      (rows.assign({3, 1, 2}), ...);
      throw 1;
    }
    --steps;
  }
};
/// How many keys and values the containers inside a flat one have.
template <class C> int count_in_rows(const C &all) {
  if constexpr (is_a_set<C>) {
    return static_cast<int>(all.size());
  } else {
    return static_cast<int>(all.keys().size() + all.values().size());
  }
}
/// Does something with a flat container that stands on such a vector, which
/// fails after some steps. Nobody knows the order then, so all has to go.
template <class C, class Action>
void leaves_nothing(C &all, Action action, int steps = 0) {
  all = {element<C>(1), element<C>(2), element<C>(4)};
  bool failed = false;
  clumsy::steps = steps;
  try {
    action(all);
  } catch (int) {
    failed = true;
  }
  clumsy::steps = -1;
  CHECK(failed);
  CHECK_EQ(count_in_rows(all), 0);
}
template <class C> void takes_empty_ones(C &all) {
  if constexpr (is_a_set<C>) {
    all.replace(typename C::container_type());
  } else {
    all.replace(typename C::key_container_type(),
                typename C::mapped_container_type());
  }
}
template <class C> void stands_on_a_clumsy_one() {
  C all;
  C other;
  leaves_nothing(all, [](C &one) { one.insert(element<C>(3)); });
  leaves_nothing(all, [](C &one) { one.erase(2); });
  leaves_nothing(all, [&](C &one) { one = other; });
  leaves_nothing(all, [&](C &one) { one = static_cast<C &&>(other); });
  leaves_nothing(all, [&](C &one) { other = static_cast<C &&>(one); });
  CHECK_EQ(count_in_rows(other), 0);
  leaves_nothing(all, [](C &one) { const C moved(static_cast<C &&>(one)); });
  leaves_nothing(all, [&](C &one) { swap(one, other); });
  leaves_nothing(all, [&](C &one) { swap(other, one); });
  CHECK_EQ(count_in_rows(other), 0);
  // The first step doesn't touch the old elements.
  leaves_nothing(all, takes_empty_ones<C>, 1);
}

/// Adds elements from 50 downwards to those from 1 to 6, until an allocator has
/// no memory. All but the last one have to be there then, in order. The first
/// one has memory, so that the one that fails has others behind it.
template <class C> void is_as_before_without_memory(C &all, int allocator) {
  all.insert(element<C>(50, 50));
  int next = 49;
  numbered_failure = allocator;
  try {
    for (; next > 6; --next) {
      all.insert(element<C>(next, next));
    }
  } catch (const no_memory &) {
    CHECK(next > 6);
  }
  numbered_failure = 0;
  CHECK_EQ(static_cast<int>(all.size()), 6 + (50 - next));
  int key = 1;
  for (const auto &one : all) {
    CHECK_EQ(key_of(one), key);
    key = key == 6 ? next + 1 : key + 1;
  }
}

/// Can fail like a fragile one, but not when it is moved.
struct careful : fragile {
  careful(int number) : fragile(number) {}
  careful(const careful &) = default;
  careful(careful &&other) noexcept : fragile(other.value) {}
  careful &operator=(const careful &) = default;
  careful &operator=(careful &&other) noexcept {
    value = other.value;
    return *this;
  }
  ~careful() = default;
};
#endif

#endif
