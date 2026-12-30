// Calls without a namespace that find the functions of std and ours, because an
// iterator of std is about a type of ours. They have to choose those of std.
#include "check.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/tuple.hpp>

#include <algorithm>
#include <type_traits>
#include <vector>

namespace hs = headstart;

namespace {
using one = hs::tuple<int>;
template <class T, class U>
inline constexpr bool has_type = std::is_same_v<std::remove_cv_t<T>, U>;

struct rows {
  std::vector<one> a = {one(1), one(2), one(3)};
  std::vector<one> b = {one(1), one(2), one(4)};
};
constexpr auto is_less = [](const one &x, const one &y) { return x < y; };
constexpr auto is_same_one = [](const one &x, const one &y) { return x == y; };
constexpr auto is_two = [](const one &x) { return x == one(2); };
} // namespace

// All of this at run time only: std has no constexpr vector in C++17.
TEST(algorithm, copies_with_std_if_both_fit) {
  using namespace std; // NOLINT(google-build-using-namespace): as beginners do.
  rows r;
  copy(r.a.begin(), r.a.end(), r.b.begin());
  copy_n(r.a.begin(), 2, r.b.begin());
  copy_backward(r.a.begin(), r.a.end(), r.b.end());
  move(r.a.begin(), r.a.end(), r.b.begin());
  move_backward(r.a.begin(), r.a.end(), r.b.end());
  CHECK(r.b[2] == one(3));
  fill(r.b.begin(), r.b.end(), one(7));
  fill_n(r.b.begin(), 1, one(8));
  CHECK(r.b[0] == one(8) && r.b[2] == one(7));
  reverse(r.a.begin(), r.a.end());
  CHECK(rotate(r.a.begin(), r.a.begin() + 1, r.a.end()) == r.a.begin() + 2);
  CHECK(r.a[0] == one(2));
  CHECK(remove(r.a.begin(), r.a.end(), one(1)) == r.a.end() - 1);
  CHECK(remove_if(r.a.begin(), r.a.end(), is_two) != r.a.end());
}

TEST(algorithm, compares_with_std_if_both_fit) {
  using namespace std; // NOLINT(google-build-using-namespace)
  const rows r;
  const auto a = r.a.begin();
  const auto z = r.a.end();
  const auto b = r.b.begin();
  const auto y = r.b.end();
  const auto found = mismatch(a, z, b);
  static_assert(
      has_type<decltype(found), std::pair<std::decay_t<decltype(a)>,
                                          std::decay_t<decltype(b)>>>);
  CHECK(mismatch(a, z, b, is_same_one) == found);
  CHECK(mismatch(a, z, b, y) == found);
  CHECK(mismatch(a, z, b, y, is_same_one) == found);
  CHECK(!equal(a, z, b) && !equal(a, z, b, is_same_one));
  CHECK(!equal(a, z, b, y) && !equal(a, z, b, y, is_same_one));
  CHECK(lexicographical_compare(a, z, b, y));
  CHECK(lexicographical_compare(a, z, b, y, is_less));
#if __cpp_lib_three_way_comparison >= 201907L && !defined(_LIBCPP_VERSION)
  CHECK(lexicographical_compare_three_way(
            a, z, b, y, [](const one &x, const one &w) {
              return hs::get<0>(x) <=> hs::get<0>(w);
            }) < 0);
#endif
}

TEST(algorithm, searches_with_std_if_both_fit) {
  using namespace std; // NOLINT(google-build-using-namespace)
  const rows r;
  const auto a = r.a.begin();
  const auto z = r.a.end();
  const one two(2);
  CHECK(find(a, z, two) == a + 1);
  CHECK(find_if(a, z, is_two) == a + 1);
  CHECK(find_if_not(a, z, is_two) == a);
  CHECK(lower_bound(a, z, two) == a + 1);
  CHECK(lower_bound(a, z, two, is_less) == a + 1);
  CHECK(upper_bound(a, z, two) == a + 2);
  CHECK(upper_bound(a, z, two, is_less) == a + 2);
  static_assert(
      has_type<
          decltype(equal_range(a, z, two)),
          std::pair<std::decay_t<decltype(a)>, std::decay_t<decltype(a)>>>);
  CHECK(equal_range(a, z, two, is_less).second == a + 2);
  CHECK(binary_search(a, z, two) && binary_search(a, z, two, is_less));
}

TEST(algorithm, chooses_with_std_if_both_fit) {
  using namespace std; // NOLINT(google-build-using-namespace)
  const std::vector<one> a = {one(1)};
  const std::vector<one> b = {one(2)};
  const std::vector<one> c = {one(3)};
  CHECK(&(min)(a, b) == &a && &(min)(a, b, std::less<>()) == &a);
  CHECK(&(max)(a, b) == &b && &(max)(a, b, std::less<>()) == &b);
  CHECK((min)({a, b}) == a && (min)({a, b}, std::less<>()) == a);
  CHECK((max)({a, b}) == b && (max)({a, b}, std::less<>()) == b);
  using both = std::pair<const std::vector<one> &, const std::vector<one> &>;
  static_assert(has_type<decltype(minmax(a, b)), both>);
  CHECK(&minmax(b, a, std::less<>()).first == &a);
  CHECK(minmax({b, a}).first == a);
  CHECK(minmax({b, a}, std::less<>()).first == a);
  CHECK(&clamp(a, b, c) == &b && &clamp(a, b, c, std::less<>()) == &b);
}
