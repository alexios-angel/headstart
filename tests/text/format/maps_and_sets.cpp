#include "check.hpp"
#include "say.hpp"
#include <headstart/array.hpp>
#include <headstart/map.hpp>
#include <headstart/set.hpp>
#include <headstart/unordered_map.hpp>
#include <headstart/unordered_set.hpp>

namespace {
using kind = hs::range_format;
template <class T> constexpr kind kind_of = hs::format_kind<T>;
} // namespace

TEST(format, kinds_of_ranges) {
  static_assert(kind_of<int[3]> == kind::sequence);
  static_assert(kind_of<hs::string> == kind::sequence);
  static_assert(kind_of<hs::array<hs::pair<int, int>, 1>> == kind::sequence);
  static_assert(kind_of<hs::set<int>> == kind::set);
  static_assert(kind_of<hs::multiset<hs::pair<int, int>>> == kind::set);
  static_assert(kind_of<hs::unordered_set<int>> == kind::set);
  static_assert(kind_of<hs::map<int, int>> == kind::map);
  static_assert(kind_of<hs::multimap<int, int>> == kind::map);
  static_assert(kind_of<hs::unordered_map<int, int>> == kind::map);
}

CONSTEXPR_20_TEST(format, write_sets) {
  const hs::set<int> some{3, 1, 2};
  CHECK_EQ(say::with("{}", some), "{1, 2, 3}");
  CHECK_EQ(say::with("{:n}", some), "1, 2, 3");
  CHECK_EQ(say::with("{::02}", some), "{01, 02, 03}");
  CHECK_EQ(say::with("{:_>11}", some), "__{1, 2, 3}");
  CHECK_EQ(say::with("{}", hs::set<int>()), "{}");
  CHECK_EQ(say::with("{:s} {}", hs::set<char>{'b', 'a'}, hs::set<char>{'c'}),
           "ab {'c'}");
}

CONSTEXPR_20_TEST(format, write_maps) {
  const hs::map<int, hs::string_view> names{{2, "two"}, {1, "one"}};
  CHECK_EQ(say::with("{}", names), R"({1: "one", 2: "two"})");
  CHECK_EQ(say::with("{:n}", names), R"(1: "one", 2: "two")");
  CHECK_EQ(say::with("{:m}", names), R"({1: "one", 2: "two"})");
  CHECK_EQ(say::with("{:nm}", names), R"(1: "one", 2: "two")");
  CHECK_EQ(say::with("{::*>9}", names), R"({*1: "one", *2: "two"})");
  CHECK_EQ(say::with("{:22}|", names), R"({1: "one", 2: "two"}  |)");
  CHECK_EQ(say::with("{}", hs::multimap<char, int>{{'a', 1}, {'a', 2}}),
           "{'a': 1, 'a': 2}");
  CHECK_EQ(say::wide(L"{}", hs::map<int, int>{{1, 2}}), L"{1: 2}");
}

TEST(format, write_containers_with_hashes) {
  CHECK_EQ(say::with("{}", hs::unordered_set<int>{5}), "{5}");
  CHECK_EQ(say::with("{}", hs::unordered_map<int, char>{{5, 'x'}}), "{5: 'x'}");
}

// A range of pairs can look like a map, too.
CONSTEXPR_TEST(format, write_pairs_like_a_map) {
  const hs::array<hs::pair<int, char>, 2> pairs{{{1, 'a'}, {2, 'b'}}};
  CHECK_EQ(say::with("{:m}", pairs), "{1: 'a', 2: 'b'}");
  CHECK_EQ(say::with("{:nm}", pairs), "1: 'a', 2: 'b'");
  CHECK_EQ(say::with("{::m}", pairs), "[1: 'a', 2: 'b']");
  CHECK_EQ(say::with("{:m:}", pairs), "{1: 'a', 2: 'b'}");
}
