// Headstart and std in one file: types of the one in containers and algorithms
// of the other, and calls that find the functions of both.
#include "check.hpp"

#include <headstart/headstart.hpp>

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <numeric>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace hs = headstart;

namespace {
/// A type of a user that has to do with Headstart only through its base.
struct derived : hs::tuple<int> {
  using tuple::tuple;
};
/// The same through an argument of the template.
template <class T> struct around {
  T value;
  friend bool operator<(const around &a, const around &b) {
    return a.value < b.value;
  }
};
} // namespace

// All of this at run time only: std has no constexpr containers in C++17.
TEST(beside_std, our_types_in_its_containers_and_algorithms) {
  std::vector<hs::pair<int, int>> pairs = {{3, 1}, {1, 2}, {2, 5}};
  std::sort(pairs.begin(), pairs.end());
  CHECK_EQ(pairs[0].first, 1);
  std::reverse(pairs.begin(), pairs.end());
  CHECK_EQ(pairs[0].first, 3);
  std::rotate(pairs.begin(), pairs.begin() + 1, pairs.end());
  CHECK_EQ(pairs[0].first, 2);

  std::vector<around<hs::optional<int>>> optionals = {{2}, {hs::nullopt}, {1}};
  std::sort(optionals.begin(), optionals.end());
  CHECK(!optionals[0].value);
  std::reverse(optionals.begin(), optionals.end());
  CHECK_EQ(*optionals[0].value, 2);

  int one = 1;
  int two = 2;
  std::vector<hs::reference_wrapper<int>> references = {two, one};
  std::reverse(references.begin(), references.end());
  CHECK_EQ(references[0].get(), 1);

  std::map<hs::tuple<int>, hs::optional<std::string>> map;
  map.emplace(3, "three");
  CHECK(*map.find(hs::tuple<int>(3))->second == "three");
  const std::function<int(hs::tuple<int>)> f = [](hs::tuple<int> t) {
    return hs::get<0>(t);
  };
  CHECK_EQ(f(hs::tuple<int>(5)), 5);
}

TEST(beside_std, calls_that_find_both_choose_std) {
  using namespace std; // NOLINT(google-build-using-namespace): as beginners do.
  derived a(1);
  derived b(2);
  swap(a, b);
  CHECK_EQ(hs::get<0>(a), 2);
  around<hs::tuple<int>> array[2] = {{hs::tuple<int>(1)}, {hs::tuple<int>(2)}};
  around<hs::tuple<int>> other[2] = {{hs::tuple<int>(3)}, {hs::tuple<int>(4)}};
  swap(array, other);
  CHECK_EQ(hs::get<0>(array[0].value), 3);

  std::vector<hs::tuple<int>> v(3, hs::tuple<int>(7));
  CHECK_EQ(distance(begin(v), end(v)), 3);
  // Without the 1, GCC doesn't look at the parameter that decides.
  CHECK_EQ(hs::get<0>(*next(begin(v), 1)), 7);
  CHECK_EQ(hs::get<0>(*prev(end(v), 2)), 7);
  CHECK_EQ(hs::get<0>(*rbegin(v)), 7);
  CHECK_EQ(size(v), 3U);
  CHECK(!empty(v));
  CHECK(data(v) == addressof(v[0]));
  const derived old = exchange(a, derived(9));
  CHECK_EQ(hs::get<0>(old), 2);
  CHECK_EQ(hs::get<0>(as_const(a)), 9);
  const auto pair = make_pair(hs::tuple<int>(1), 2);
  static_assert(
      hs::is_same_v<decltype(pair), const std::pair<hs::tuple<int>, int>>);
  CHECK(&ref(a).get() == &a);
}

TEST(beside_std, a_list_of_our_types) {
  const std::initializer_list<derived> list = {derived(1), derived(2)};
  CHECK_EQ(end(list) - begin(list), 2);
  // For a loop like this one Visual Studio 2019 calls them in the same way.
  int sum = 0;
  for (const derived &one : {derived(3), derived(4)}) {
    sum += hs::get<0>(one);
  }
  CHECK_EQ(sum, 7);
}
