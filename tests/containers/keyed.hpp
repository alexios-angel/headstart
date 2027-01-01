#ifndef HEADSTART_TESTS_CONTAINERS_KEYED_HPP
#define HEADSTART_TESTS_CONTAINERS_KEYED_HPP

/// \file
/// What the tests of all containers share that find an element by its key,
/// whether they sort them or not. The tests in this file ask nothing about an
/// order. Each of them is a function for a container without elements, or for
/// the type of one.

#include "check.hpp"
#include "nodes.hpp"

#include <headstart/stdexcept.hpp>
#include <headstart/tuple.hpp>
#include <headstart/utility.hpp>
#include <headstart/vector.hpp>

template <class C>
inline constexpr bool is_a_set =
    headstart::is_same_v<typename C::key_type, typename C::value_type>;

/// An element with this key for any of these containers, and the key of an
/// element.
template <class C>
constexpr typename C::value_type element(int key, int value = 0) {
  if constexpr (is_a_set<C>) {
    static_cast<void>(value);
    return key;
  } else {
    return {key, value};
  }
}
constexpr int key_of(int key) { return key; }
template <class Key, class M>
constexpr int key_of(const headstart::pair<Key, M> &one) {
  return one.first;
}
/// The place of the element with this number, counted from 0, or the end.
template <class C>
constexpr typename C::const_iterator nth(const C &all,
                                         headstart::size_t number) {
  auto at = all.begin();
  for (; number > 0; --number) {
    ++at;
  }
  return at;
}
/// The key of the element in a node.
template <class C>
HEADSTART_CONSTEXPR20 int key_in(const typename C::node_type &node) {
  if constexpr (is_a_set<C>) {
    return node.value();
  } else {
    return node.key();
  }
}

/// The keys of a table, from the smallest to the greatest, as digits of a
/// number. Looks for each of them, and into each bucket.
template <class C>
HEADSTART_CONSTEXPR20 long long digits_of_table(const C &all) {
  long long number = 0;
  headstart::size_t count = 0;
  for (int key = 0; key < 10; ++key) {
    for (auto left = all.count(key); left != 0; --left) {
      number = number * 10 + key;
      ++count;
    }
  }
  CHECK_EQ(count, all.size());
  for (headstart::size_t i = 0; i < all.bucket_count(); ++i) {
    for (auto at = all.begin(i); at != all.end(i); ++at) {
      CHECK_EQ(all.bucket(key_of(*at)), i);
      --count;
    }
  }
  CHECK_EQ(count, 0U);
  return number;
}
/// The keys as digits of a number. Those of a tree are in its order, and it has
/// to be the same from the back to the front.
template <class C> HEADSTART_CONSTEXPR20 long long digits(const C &all) {
  long long number = 0;
  headstart::size_t count = 0;
  for (const auto &one : all) {
    number = number * 10 + key_of(one);
    ++count;
  }
  CHECK_EQ(count, all.size());
  CHECK_EQ(all.empty(), count == 0);
  if constexpr (goes_back<C>) {
    long long power = 1;
    long long back = 0;
    for (auto at = all.rbegin(); at != all.rend(); ++at) {
      back += power * key_of(*at);
      power *= 10;
    }
    CHECK_EQ(number, back);
    return number;
  } else {
    return digits_of_table(all);
  }
}

/// Calls the functions of a container for the second one of an array. Visual
/// Studio can't cast from a base class to such an object in a constant, so the
/// layers of a container have to do without that.
template <class C>
HEADSTART_CONSTEXPR20 void changes_as_the_second(const C & /*none*/) {
  C both[2];
  C &one = both[1];
  CHECK(one.empty());
  one.insert(element<C>(5));
  one.emplace_hint(one.begin(), element<C>(1));
  one.insert({element<C>(3), element<C>(9), element<C>(8)});
  CHECK_EQ(digits(one), 13589);
  CHECK(one.contains(8));
  CHECK_EQ(one.erase(9), 1U);
  one.erase(one.find(8));
  CHECK_EQ(one.count(8), 0U);
  CHECK(one.equal_range(3).first == one.find(3));
  CHECK(one.cbegin() != one.cend());
  CHECK(one.max_size() > 1000U);

  both[0] = one;
  CHECK(one == both[0]);
  one = {element<C>(7)};
  CHECK(one != both[0]);
  one.swap(both[0]);
  CHECK_EQ(digits(one), 135);
  one = both[0];
  CHECK_EQ(digits(one), 7);
  one.clear();
  one = static_cast<C &&>(both[0]);
  CHECK_EQ(digits(one), 7);
  CHECK_EQ(erase_if(one, [](const auto &) { return true; }), 1U);
  CHECK(one.empty());
}

/// Checks a type that the compiler has found.
template <class Expected, class T> constexpr void is_a(const T & /*value*/) {
  static_assert(headstart::is_same_v<T, Expected>);
}
/// What `C{...}` makes of one element, of three, and of the container with
/// these three. That is a copy, and not a container with a container. GCC 10
/// confuses the two if a set is const, with the standard library, too.
template <class C, class One, class Three, class Copy>
HEADSTART_CONSTEXPR20 void
are_found_in_braces(const One &one, const Three &three, const Copy &copy) {
  is_a<C>(one);
  is_a<C>(three);
  is_a<C>(copy);
  CHECK_EQ(one.size(), 1U);
  CHECK_EQ(three.size(), 3U);
  CHECK(copy == three);
}

/// A key that is compared with a number, and that counts how many were made of
/// one. `ask` is something of which a label can be made, and which is compared
/// as one.
struct label {
  int number;
  int *made;
  constexpr label(int of, int *counter) : number(of), made(counter) { ++*made; }
};
struct ask {
  int number;
  int *made;
  constexpr operator label() const { return {number, made}; }
};
/// Stands for a key, but it becomes a place when it moves.
template <class It> struct key_or_place {
  int number;
  It place;
  constexpr operator It() && { return place; }
};
constexpr int number_of(int one) { return one; }
constexpr int number_of(const label &one) { return one.number; }
constexpr int number_of(const ask &one) { return one.number; }
template <class It> constexpr int number_of(const key_or_place<It> &one) {
  return one.number;
}

struct smaller_number {
  using is_transparent = void;
  template <class A, class B>
  constexpr bool operator()(const A &a, const B &b) const {
    return number_of(a) < number_of(b);
  }
};
struct same_number {
  using is_transparent = void;
  template <class A, class B>
  constexpr bool operator()(const A &a, const B &b) const {
    return number_of(a) == number_of(b);
  }
};
struct hash_of_number {
  using is_transparent = void;
  template <class A> constexpr headstart::size_t operator()(const A &a) const {
    return static_cast<headstart::size_t>(number_of(a));
  }
};

/// Can only be moved, and tells how often it was.
struct ticket {
  int number;
  int moves = 0;
  constexpr explicit ticket(int of) : number(of) {}
  ticket(const ticket &) = delete;
  ticket &operator=(const ticket &) = delete;
  constexpr ticket(ticket &&other) noexcept
      : number(other.number), moves(other.moves + 1) {
    other.number = -1;
  }
  constexpr ticket &operator=(ticket &&other) noexcept {
    number = other.number;
    moves = other.moves + 1;
    other.number = -1;
    return *this;
  }
  ~ticket() = default;
  friend constexpr bool operator==(const ticket &a, const ticket &b) {
    return a.number == b.number;
  }
  friend constexpr bool operator<(const ticket &a, const ticket &b) {
    return a.number < b.number;
  }
};

/// What insert() gives: the place of the element, and whether it is new if that
/// is told.
template <class It>
constexpr bool tells(const headstart::pair<It, bool> &done, int key,
                     bool is_new) {
  return key_of(*done.first) == key && done.second == is_new;
}
template <class It>
constexpr bool tells(const It &done, int key, bool /*is_new*/) {
  return key_of(*done) == key;
}
/// One number for containers that have a key once, and another one for the
/// others.
template <class C> constexpr int once_or_many(int once, int many) {
  using added = decltype(headstart::declval<C &>().insert(element<C>(1)));
  return headstart::is_same_v<added, typename C::iterator> ? many : once;
}

// Elements that come and go.

template <class C> HEADSTART_CONSTEXPR20 void adds_elements(C &all) {
  const auto two = element<C>(2);
  CHECK(tells(all.insert(two), 2, true));
  CHECK(tells(all.insert(two), 2, false));
  CHECK(tells(all.insert(element<C>(1)), 1, true));
  CHECK(tells(all.emplace(element<C>(3)), 3, true));
  CHECK(tells(all.emplace(two), 2, false));
  CHECK_EQ(digits(all), once_or_many<C>(123, 12223));
  all.insert({element<C>(5), element<C>(4), element<C>(5)});
  CHECK_EQ(digits(all), once_or_many<C>(12345, 12223455));
  const headstart::vector<typename C::value_type> more{element<C>(7),
                                                       element<C>(6)};
  all = {};
  all.insert(more.begin(), more.end());
  all.insert_range(more);
  CHECK_EQ(digits(all), once_or_many<C>(67, 6677));
  CHECK_EQ(key_of(*all.insert(all.begin(), two)), 2);
  CHECK_EQ(key_of(*all.insert(all.end(), element<C>(8))), 8);
  CHECK_EQ(key_of(*all.emplace_hint(all.end(), element<C>(9))), 9);
  CHECK_EQ(digits(all), once_or_many<C>(26789, 2667789));
}
/// A key may come as a part of a pair of other types, or be made of something
/// else, for which there has to be an element first. The keys are of type long.
template <class Map>
HEADSTART_CONSTEXPR20 void adds_what_becomes_an_element(Map &all) {
  CHECK(all.emplace(1, 10).second);
  CHECK(all.emplace(2L, 20).second);
  CHECK(!all.emplace(2L, 21).second);
  CHECK(!all.emplace(2, 22).second);
  CHECK(all.insert(headstart::pair<int, int>(3, 30)).second);
  CHECK(all.insert(headstart::pair<long, int>(4, 40)).second);
  CHECK(!all.insert(headstart::pair<const long, int>(4, 41)).second);
  CHECK(all.insert({5, 50}).second);
  CHECK(all.emplace(headstart::piecewise_construct, headstart::tuple<int>(6),
                    headstart::tuple<int>(60))
            .second);
  CHECK(all.emplace().second);
  CHECK(!all.emplace().second);
  CHECK_EQ(all.insert(all.begin(), headstart::pair<int, int>(7, 70))->second,
           70);
  CHECK_EQ(all.size(), 8U);
  for (long i = 0; i < 8; ++i) {
    CHECK_EQ(all.at(i), i * 10);
  }
}

template <class C> HEADSTART_CONSTEXPR20 void takes_elements_away(C &all) {
  all = {element<C>(1), element<C>(2), element<C>(2),
         element<C>(3), element<C>(4), element<C>(5)};
  CHECK_EQ(static_cast<int>(all.erase(2)), once_or_many<C>(1, 2));
  CHECK_EQ(all.erase(2), 0U);
  CHECK_EQ(all.erase(9), 0U);
  int next = key_of(*nth(all, 1));
  CHECK_EQ(key_of(*all.erase(all.begin())), next);
  next = key_of(*nth(all, 1));
  CHECK_EQ(key_of(*all.erase(all.cbegin())), next);
  const auto behind = all.erase(nth(all, 1));
  CHECK(behind == all.end());
  CHECK_EQ(digits(all), next);
}
template <class C> HEADSTART_CONSTEXPR20 void takes_a_row_away(C &all) {
  all = {element<C>(1), element<C>(2), element<C>(3), element<C>(4)};
  const int last = key_of(*nth(all, 3));
  const int sum = key_of(*all.begin()) + last;
  CHECK_EQ(key_of(*all.erase(nth(all, 1), nth(all, 3))), last);
  CHECK_EQ(digits(all) % 10 + digits(all) / 10, sum);
  CHECK(all.erase(all.begin(), all.begin()) == all.begin());
  CHECK_EQ(all.size(), 2U);
  const auto behind = all.erase(all.begin(), all.end());
  CHECK(behind == all.end());
  CHECK_EQ(digits(all), 0);
  all.clear();
  CHECK_EQ(digits(all), 0);
}
template <class C>
HEADSTART_CONSTEXPR20 void takes_away_what_passes_a_test(C &all) {
  for (int i = 1; i < 10; ++i) {
    all.insert(element<C>(i));
  }
  int asked = 0;
  const auto is_even = [&asked](const auto &one) {
    ++asked;
    return key_of(one) % 2 == 0;
  };
  CHECK_EQ(erase_if(all, is_even), 4U);
  CHECK_EQ(asked, 9); // Each of them is asked once.
  CHECK_EQ(digits(all), 13579);
  CHECK_EQ(erase_if(all, is_even), 0U);
  CHECK_EQ(erase_if(all, [](const auto &) { return true; }), 5U);
  CHECK_EQ(digits(all), 0);
}
/// What can be both a key and a place is what its value category says.
template <class C> HEADSTART_CONSTEXPR20 void tells_a_key_from_a_place(C &all) {
  using both = key_or_place<typename C::const_iterator>;
  all = {element<C>(1), element<C>(2), element<C>(3), element<C>(4)};
  both three{3, all.begin()};
  CHECK_EQ(all.erase(three), 1U);
  three.place = all.find(4);
  all.erase(static_cast<both &&>(three));
  CHECK_EQ(digits(all), 12);
}
/// The key may be that of an element that goes.
template <class C> HEADSTART_CONSTEXPR20 void takes_a_key_of_its_own(C &all) {
  all = {element<C>(1), element<C>(2), element<C>(2), element<C>(3)};
  const auto &two = *all.find(2);
  if constexpr (is_a_set<C>) {
    all.erase(two);
  } else {
    all.erase(two.first);
  }
  CHECK_EQ(digits(all), 13);
  all.insert(*all.begin());
  CHECK_EQ(static_cast<int>(all.size()), once_or_many<C>(2, 3));
}
/// Elements stay where they are, whatever happens to the others.
template <class C> HEADSTART_CONSTEXPR20 void never_moves_an_element(C &all) {
  all.insert(element<C>(50));
  const auto *const place = &*all.find(50);
  for (int i = 0; i < 30; ++i) {
    all.insert(element<C>(i * 7 % 40));
  }
  for (int i = 0; i < 40; ++i) {
    all.erase(i);
  }
  CHECK(&*all.find(50) == place);
  CHECK_EQ(all.size(), 1U);
}

// Nodes that leave one container and go into another one.

template <class C> HEADSTART_CONSTEXPR20 void takes_nodes_out_and_in(C &all) {
  all.insert({element<C>(1), element<C>(2), element<C>(3)});
  const auto *const place = &*all.find(2);
  typename C::node_type node = all.extract(2);
  CHECK(node);
  CHECK(!node.empty());
  CHECK_EQ(key_in<C>(node), 2);
  CHECK_EQ(digits(all), 13);
  CHECK(all.extract(2).empty());
  CHECK_EQ(key_in<C>(all.extract(all.find(1))), 1);
  all.insert(static_cast<typename C::node_type &&>(node));
  CHECK(node.empty());
  CHECK(&*all.find(2) == place);
  CHECK_EQ(digits(all), 23);
  const auto one = all.extract(all.cbegin());
  CHECK_EQ(digits(all), 5 - key_in<C>(one));
}
template <class C>
HEADSTART_CONSTEXPR20 void takes_out_what_is_a_key_or_a_place(C &all) {
  using both = key_or_place<typename C::const_iterator>;
  all = {element<C>(1), element<C>(2), element<C>(3), element<C>(4)};
  both three{3, all.find(4)};
  CHECK_EQ(key_in<C>(all.extract(three)), 3);
  CHECK_EQ(key_in<C>(all.extract(static_cast<both &&>(three))), 4);
  CHECK_EQ(digits(all), 12);
}
template <class Map>
HEADSTART_CONSTEXPR20 void says_what_became_of_a_node(Map &all) {
  all = {{1, 10}, {2, 20}};
  Map more{{2, 21}, {3, 30}};
  auto done = all.insert(more.extract(2));
  CHECK(!done.inserted);
  CHECK(done.position == all.find(2));
  CHECK_EQ(done.node.mapped(), 21);
  all.erase(2);
  done = all.insert(headstart::move(done.node));
  CHECK(done.inserted);
  CHECK(done.node.empty());
  CHECK_EQ(done.position->second, 21);
  done = all.insert(typename Map::node_type());
  CHECK(!done.inserted);
  CHECK(done.position == all.end());
  CHECK(done.node.empty());
  CHECK_EQ(digits(all), 12);
}
/// With a hint, one only gets the place, and keeps a node that isn't needed.
template <class Map>
HEADSTART_CONSTEXPR20 void puts_a_node_near_a_hint(Map &all) {
  all = {{1, 10}, {2, 20}};
  Map more{{3, 30}};
  auto node = more.extract(3);
  auto place = all.insert(all.end(), headstart::move(node));
  CHECK(place == all.find(3));
  CHECK(node.empty());
  more = {{3, 31}};
  node = more.extract(more.begin());
  place = all.insert(all.begin(), headstart::move(node));
  CHECK(place == all.find(3));
  typename Map::node_type other;
  swap(node, other);
  CHECK(node.empty());
  CHECK_EQ(other.mapped(), 31);
  CHECK(all.insert(all.begin(), typename Map::node_type()) == all.end());
  CHECK_EQ(all.at(3), 30);
}
/// The key of a map is const in its element, so a constant can't change it.
template <class Map> void gives_an_element_another_key() {
  Map all{{1, 1}, {2, 2}, {3, 3}};
  const int *const place = &all.at(1);
  auto node = all.extract(1);
  node.key() = 4;
  node.mapped() = 5;
  CHECK(all.insert(headstart::move(node)).inserted);
  CHECK_EQ(digits(all), 234);
  CHECK_EQ(all.at(4), 5);
  CHECK(&all.at(4) == place);
}
template <class Set> HEADSTART_CONSTEXPR20 void holds_a_node(Set &all) {
  using node_type = typename Set::node_type;
  all = {1, 2, 3};
  const node_type none;
  CHECK(none.empty());
  CHECK(!none);
  node_type a = all.extract(1);
  node_type b = all.extract(2);
  swap(a, b);
  CHECK_EQ(a.value(), 2);
  a.swap(b);
  CHECK_EQ(a.value(), 1);
  a = headstart::move(b);
  CHECK_EQ(a.value(), 2);
  CHECK(b.empty());
  node_type c = headstart::move(a);
  CHECK(a.empty());
  CHECK_EQ(c.value(), 2);
  c.value() = 5;
  a = node_type();
  CHECK(a.empty());
  c.swap(a);
  CHECK(c.empty());
  CHECK(all.insert(headstart::move(a)).inserted);
  CHECK_EQ(digits(all), 35);
  is_a<headstart::allocator<int>>(none.get_allocator());
}
/// `Other` is a set with other functions.
template <class Set, class Other, class Multiset>
HEADSTART_CONSTEXPR20 void takes_the_elements_of_another() {
  Set all{1, 3, 5};
  Other more{5, 4, 3, 2};
  const int *const four = &*more.find(4);
  all.merge(more);
  CHECK_EQ(digits(all), 12345);
  CHECK_EQ(more.size(), 2U);
  CHECK(more.contains(3) && more.contains(5));
  CHECK(&*all.find(4) == four);
  Multiset many{1, 1, 5, 6, 6};
  all.merge(headstart::move(many));
  CHECK_EQ(digits(all), 123456);
  CHECK_EQ(digits(many), 1156);
  many.merge(all);
  CHECK_EQ(digits(many), 1112345566);
  CHECK(all.empty());
  many.merge(many);
  CHECK_EQ(digits(many), 1112345566);
}

// Values that are found by their keys.

template <class Map>
HEADSTART_CONSTEXPR20 void index_makes_what_is_missing(Map &all) {
  all[3] = 30;
  CHECK_EQ(all[3], 30);
  CHECK_EQ(all[4], 0);
  ++all[4];
  const int key = 4;
  ++all[key];
  CHECK_EQ(all[4], 2);
  CHECK_EQ(all.size(), 2U);
}
/// The values are maps themselves.
template <class Map> HEADSTART_CONSTEXPR20 void is_the_value_of_another_map() {
  using inner = typename Map::mapped_type;
  Map all{{1, {{2, 3}}}};
  all.insert(*all.begin());
  all.insert({2, all.at(1)});
  CHECK_EQ(all.at(2).at(2), 3);
  Map copy = all;
  CHECK(copy == all);
#if HEADSTART_GCC == 11
  // It doesn't find the way from a base of such an object back to the object.
  if (headstart::is_constant_evaluated()) {
    return;
  }
#endif
  copy[2] = {{4, 5}};
  const inner last = copy[2]; // In a flat map, a new key may move it.
  copy[3] = last;
  copy[1] = static_cast<inner &&>(copy[2]);
  CHECK_EQ(copy.at(1).at(4) + copy.at(3).at(4), 10);
  CHECK(copy.at(2).empty());
}
template <class Map>
HEADSTART_CONSTEXPR20 void at_finds_what_is_there(Map &all) {
  all = {{1, 10}, {2, 20}};
  all.at(1) = 11;
  const Map &same = all;
  CHECK_EQ(same.at(1), 11);
  CHECK_EQ(same.at(2), 20);
}
#if HEADSTART_EXCEPTIONS
/// An exception in a constant is an error.
template <class Map> void at_throws_if_nothing_is_there() {
  Map all{{1, 10}};
  const Map &same = all;
  int caught = 0;
  for (int i = 0; i < 2; ++i) {
    try {
      static_cast<void>(i == 0 ? all.at(2) : same.at(0));
    } catch (const headstart::out_of_range &) {
      ++caught;
    }
  }
  CHECK_EQ(caught, 2);
}
#endif
/// Keys and values are tickets.
template <class Map>
HEADSTART_CONSTEXPR20 void try_emplace_keeps_what_it_does_not_need(Map &all) {
  ticket key(1);
  ticket value(10);
  CHECK(all.try_emplace(static_cast<ticket &&>(key),
                        static_cast<ticket &&>(value))
            .second);
  CHECK_EQ(key.number, -1);
  CHECK_EQ(value.number, -1);
  CHECK_EQ(all.begin()->first.moves, 1);
  CHECK_EQ(all.begin()->second.moves, 1);

  key.number = 1;
  value.number = 20;
  const auto again = all.try_emplace(static_cast<ticket &&>(key),
                                     static_cast<ticket &&>(value));
  CHECK(!again.second);
  CHECK(again.first == all.begin());
  CHECK_EQ(key.number, 1);
  CHECK_EQ(value.number, 20);
  CHECK_EQ(again.first->second.number, 10);

  // The value is made in its place, of what it needs.
  key.number = 2;
  CHECK_EQ(all.try_emplace(static_cast<ticket &&>(key), 5).first->second.moves,
           0);
  key.number = 0;
  const auto near =
      all.try_emplace(all.begin(), static_cast<ticket &&>(key), 6);
  CHECK_EQ(near->first.number, 0);
  CHECK_EQ(near->second.number, 6);

  all.insert_or_assign(ticket(2), ticket(7));
  all.insert_or_assign(ticket(3), ticket(8));
  CHECK_EQ(all.at(ticket(2)).number, 7);
  CHECK_EQ(all.at(ticket(2)).moves, 1);
  CHECK_EQ(all.at(ticket(3)).moves, 1);
  CHECK_EQ(all.size(), 4U);
}
template <class Map>
HEADSTART_CONSTEXPR20 void insert_or_assign_does_one_of_both(Map &all) {
  const int key = 1;
  CHECK(all.insert_or_assign(key, 10).second);
  CHECK(!all.insert_or_assign(key, 11).second);
  CHECK(!all.insert_or_assign(1, 12).second);
  CHECK_EQ(all.at(1), 12);
  CHECK_EQ(all.insert_or_assign(all.end(), key, 13)->second, 13);
  CHECK_EQ(all.insert_or_assign(all.end(), 2, 20)->second, 20);
  CHECK_EQ(all.try_emplace(key, 5).first->second, 13);
  CHECK_EQ(all.try_emplace(3).first->second, 0);
  CHECK_EQ(all.try_emplace(all.end(), key, 4)->second, 13);
  CHECK_EQ(all.try_emplace(all.end(), 5, 4)->second, 4);
  CHECK_EQ(digits(all), 1235);
}
/// The keys are labels, and the functions of the map take what is like a label.
/// Since C++26 all of these functions do, too.
template <class Map>
HEADSTART_CONSTEXPR20 void makes_a_key_only_when_it_has_to(Map &all) {
  int made = 0;
  const ask one{1, &made};
  all[one] = 10;
  CHECK_EQ(made, 1);
  all[one] = 11;
  all[ask{1, &made}] += 1;
  CHECK_EQ(all.at(1), 12);
  CHECK(!all.try_emplace(one, 5).second);
  CHECK(!all.insert_or_assign(one, 13).second);
  const auto first = all.begin();
  CHECK(all.try_emplace(all.end(), one, 5) == first);
  CHECK(all.insert_or_assign(all.end(), one, 14) == first);
  CHECK_EQ(made, 1);
  CHECK(all.try_emplace(ask{2, &made}, 20).second);
  CHECK(all.insert_or_assign(ask{3, &made}, 30).second);
  CHECK_EQ(made, 3);
  const auto &same = all;
  CHECK_EQ(same.at(one), 14);
  CHECK_EQ(same.at(ask{3, &made}), 30);
  CHECK_EQ(made, 3);
}
/// The same for a set of labels.
template <class Set>
HEADSTART_CONSTEXPR20 void makes_an_element_only_when_it_has_to(Set &all) {
  int made = 0;
  const ask one{1, &made};
  CHECK(all.insert(one).second);
  CHECK(!all.insert(one).second);
  const auto first = all.begin();
  CHECK(all.insert(all.end(), one) == first);
  CHECK_EQ(made, 1);
  CHECK(all.insert(ask{3, &made}).second);
  CHECK_EQ(all.insert(all.end(), ask{2, &made})->number, 2);
  CHECK_EQ(made, 3);
  CHECK_EQ(all.size(), 3U);
}

// Whose memory it is. The allocators are of the kind booking_allocator.

/// Copies, moves and swaps two containers with different allocators. The
/// numbers say whose allocator there is afterwards.
template <class C>
HEADSTART_CONSTEXPR20 void goes_along(int after_copy, int after_move,
                                      int after_swap) {
  using alloc = typename C::allocator_type;
  book in;
  {
    C a({element<C>(1), element<C>(2)}, alloc(in, 1));
    C b({element<C>(3)}, alloc(in, 2));
    b = a;
    CHECK_EQ(digits(b), 12);
    CHECK_EQ(digits(a), 12);
    CHECK_EQ(b.get_allocator().number, after_copy);
    C c({element<C>(4)}, alloc(in, 3));
    c = headstart::move(a);
    CHECK_EQ(digits(c), 12);
    CHECK_EQ(digits(a), 0);
    CHECK_EQ(c.get_allocator().number, after_move);
    C d({element<C>(5), element<C>(6)}, c.get_allocator());
    if (after_swap != 3) {
      C e({element<C>(7)}, alloc(in, 4));
      swap(d, e);
      CHECK_EQ(digits(d), 7);
      CHECK_EQ(digits(e), 56);
      CHECK_EQ(d.get_allocator().number, after_swap);
    } else {
      swap(c, d);
      CHECK_EQ(digits(c), 56);
      CHECK_EQ(digits(d), 12);
    }
  }
  CHECK_EQ(in.all_blocks(), 0);
  CHECK_EQ(in.all_living(), 0);
}
template <class Set> HEADSTART_CONSTEXPR20 void is_made_with_an_allocator() {
  using alloc = typename Set::allocator_type;
  book in;
  {
    const Set a({1, 2, 3}, alloc(in, 1));
    Set b(a, alloc(in, 2));
    CHECK_EQ(digits(b), 123);
    const int *const first = &*b.begin();
    Set c(headstart::move(b), alloc(in, 2));
    CHECK(&*c.begin() == first);
    CHECK(b.empty());
    Set d(headstart::move(c), alloc(in, 3));
    CHECK(&*d.begin() != first);
    CHECK_EQ(digits(d), 123);
    CHECK(c.empty());
    CHECK_EQ(in.living[1], 3);
    CHECK_EQ(in.living[2], 0);
    CHECK_EQ(in.living[3], 3);
    const Set e(alloc(in, 4));
    CHECK(e.empty());
    CHECK_EQ(in.blocks[4], 0);
  }
  CHECK_EQ(in.all_blocks(), 0);
}
/// Values that can only be moved get into the memory of another allocator, too.
/// They are of the type unique_ptr<int>.
template <class Map>
HEADSTART_CONSTEXPR20 void moves_elements_to_another_allocator() {
  using alloc = typename Map::allocator_type;
  book in;
  {
    Map a(alloc(in, 1));
    a[1] = headstart::make_unique<int>(10);
    a.try_emplace(2, headstart::make_unique<int>(20));
    const int *const ten = a[1].get();
    Map b(headstart::move(a), alloc(in, 2));
    CHECK(b[1].get() == ten);
    CHECK_EQ(*b[2], 20);
    Map c(alloc(in, 3));
    c = headstart::move(b);
    CHECK(c[1].get() == ten);
    CHECK(b.empty());
  }
  CHECK_EQ(in.all_blocks(), 0);
  CHECK_EQ(in.all_living(), 0);
}
/// The same with such a key, which is const in its element.
template <class Map> void moves_keys_to_another_allocator() {
  using alloc = typename Map::allocator_type;
  book in;
  {
    Map a(alloc(in, 1));
    a[headstart::make_unique<int>(10)] = 1;
    const int *const ten = a.begin()->first.get();
    Map b(headstart::move(a), alloc(in, 2));
    CHECK(b.begin()->first.get() == ten);
    CHECK_EQ(b.begin()->second, 1);
  }
  CHECK_EQ(in.all_blocks(), 0);
}
/// A node goes back to the allocator that made it, and takes it along.
template <class Set>
HEADSTART_CONSTEXPR20 void gives_a_node_back_to_its_allocator() {
  using alloc = typename Set::allocator_type;
  using node_type = typename Set::node_type;
  book in;
  {
    Set all({1, 2, 3}, alloc(in, 1));
    Set same(alloc(in, 1));
    node_type node = all.extract(2);
    CHECK_EQ(node.get_allocator().number, 1);
    CHECK_EQ(in.living[1], 3);
    CHECK(same.insert(headstart::move(node)).inserted);
    node = all.extract(1);
    all.extract(3);
    CHECK_EQ(in.living[1], 2);
    node_type other = headstart::move(node);
    node = headstart::move(other);
    CHECK_EQ(node.get_allocator().number, 1);
    all.merge(same);
    CHECK_EQ(digits(all), 2);
  }
  CHECK_EQ(in.all_blocks(), 0);
  CHECK_EQ(in.all_living(), 0);
}

#if HEADSTART_EXCEPTIONS
// What is left when an element can't be copied, or when a comparison or a hash
// fails. The elements are of the type fragile.

template <class C> C make_five() {
  C all;
  for (const int i : {3, 1, 4, 2, 5}) {
    all.emplace(i);
  }
  return all;
}
/// The numbers of the elements as digits, from the smallest to the greatest. A
/// tree has them in this order.
template <class C> int number_of_all(const C &all) {
  headstart::size_t found[10] = {};
  headstart::size_t count = 0;
  int last = 0;
  for (const fragile &one : all) {
    CHECK(!goes_back<C> || last <= one.value);
    last = one.value;
    ++found[last];
    ++count;
  }
  CHECK_EQ(count, all.size());
  int number = 0;
  for (int value = 0; value < 10; ++value) {
    CHECK_EQ(all.count(value), found[value]);
    for (; found[value] != 0; --found[value]) {
      number = number * 10 + value;
    }
  }
  return number;
}
/// Lets something fail at each step, and sees that nothing has changed then.
/// Gives how often it failed.
template <class C, class Action> int leaves_all(Action action) {
  return fails_well(make_five<C>, action, [](const C &all, int living) {
    CHECK_EQ(number_of_all(all), 12345);
    CHECK_EQ(fragile::living, living);
  });
}
template <class C> void is_as_before_when_something_fails() {
  CHECK(leaves_all<C>([](C &all) { all.emplace(6); }) > 0);
  CHECK(leaves_all<C>([](C &all) { all.insert(*all.begin()); }) > 0);
  CHECK(leaves_all<C>([](C &all) { all.insert(all.begin(), fragile(6)); }) > 0);
  CHECK(leaves_all<C>([](C &all) { all.erase(fragile(3)); }) > 0);
  CHECK(leaves_all<C>([](C &all) { all.extract(fragile(3)); }) > 0);
  CHECK(leaves_all<C>([](C &all) { static_cast<void>(all.count(3)); }) > 0);
  CHECK_EQ(leaves_all<C>([](C &all) { const C copy(all); }), 5);
  CHECK_EQ(leaves_all<C>([](C &all) {
             C other;
             other.emplace(7);
             other = all;
           }),
           5);
}
template <class Multiset> void stays_usable_when_something_fails() {
  using T = typename Multiset::value_type;
  const auto is_whole = [](const Multiset &all, int /*living*/) {
    static_cast<void>(number_of_all(all));
    CHECK_EQ(static_cast<int>(all.size()), fragile::living);
  };
  CHECK(fails_well(
            make_five<Multiset>,
            [](Multiset &all) {
              const T more[] = {0, 7, 3, 3};
              all.insert(more, more + 4);
            },
            is_whole) > 4);
  CHECK(fails_well(
            make_five<Multiset>,
            [](Multiset &all) {
              erase_if(all, [](const T &one) { return one == 3; });
            },
            is_whole) >= 5);
}
template <class Set> void merges_without_a_loss() {
  Set other;
  const auto make = [&] {
    other.clear();
    for (const int i : {0, 3, 9}) {
      other.emplace(i);
    }
    return make_five<Set>();
  };
  const int failures = fails_well(
      make,
      [&](Set &all) {
        all.merge(other);
        CHECK_EQ(number_of_all(all), 123459);
        CHECK_EQ(number_of_all(other), 3);
        other.clear();
        all.clear();
      },
      [&](const Set &all, int living) {
        CHECK_EQ(all.size() + other.size(), 8U);
        CHECK_EQ(fragile::living, living);
        static_cast<void>(number_of_all(all));
        static_cast<void>(number_of_all(other));
        other.clear();
      });
  CHECK(failures > 2);
}
template <class Set> void keeps_a_node_when_a_comparison_fails() {
  auto all = make_five<Set>();
  auto node = all.extract(all.find(1));
  fragile::compares_left = 0;
  try {
    all.insert(headstart::move(node));
  } catch (int) {
    CHECK_EQ(node.value().value, 1);
  }
  fragile::refill();
  CHECK_EQ(number_of_all(all), 2345);
  CHECK(all.insert(headstart::move(node)).inserted);
  CHECK_EQ(number_of_all(all), 12345);
}
/// A constructor that fails gives everything back.
template <class C> void that_cant_be_made_leaves_nothing() {
  const auto none = [] { return 0; };
  const auto nothing = [](int, int) {};
  CHECK(fails_well(
            none,
            [](int) {
              const fragile row[] = {2, 1, 3};
              const C all(row, row + 3);
              const C copy(all);
            },
            nothing) > 5);
}
#endif

#endif
