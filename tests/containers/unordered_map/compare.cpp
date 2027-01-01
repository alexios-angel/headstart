// Whether two tables have the same elements.
#include "../tables.hpp"

namespace hs = headstart;

namespace {
using many = hs::unordered_multimap<int, int, bad_hash<2>>;

/// A number that is like NaN if it is 0: nothing is equal to it, not even the
/// same one. GCC 10 can't compare a real NaN in a constant.
struct measured {
  int number;
  [[nodiscard]] friend constexpr bool operator==(measured a, measured b) {
    return a.number == b.number && a.number != 0;
  }
};

template <class C>
HEADSTART_CONSTEXPR20 void are_equal(const C &a, const C &b, bool equal) {
  CHECK_EQ(a == b, equal);
  CHECK_EQ(b == a, equal);
  CHECK_EQ(a != b, !equal);
  CHECK_EQ(b != a, !equal);
}
} // namespace

CONSTEXPR_20_TEST(unordered_map, compares_in_any_order) {
  with_each_table([](const auto &none) {
    using table = hs::remove_cvref_t<decltype(none)>;
    table a;
    table b(100);
    for (int i = 0; i < 8; ++i) {
      a.insert(element<table>(i, 1));
      b.insert(element<table>(7 - i, 1));
    }
    are_equal(a, b, true);
    are_equal(a, none, false);
    are_equal(none, none, true);
    b.erase(3);
    are_equal(a, b, false);
    b.insert(element<table>(9, 1));
    are_equal(a, b, false);
  });
}
CONSTEXPR_20_TEST(unordered_map, compares_values) {
  using map = hs::unordered_map<int, int>;
  are_equal<map>({{1, 1}, {2, 2}}, {{2, 2}, {1, 1}}, true);
  are_equal<map>({{1, 1}, {2, 2}}, {{2, 1}, {1, 1}}, false);
}
// Equal keys may have their values in any order, but each one as often.
CONSTEXPR_20_TEST(unordered_map, compares_rows_of_values) {
  are_equal<many>({{1, 1}, {1, 2}, {1, 3}}, {{1, 3}, {1, 1}, {1, 2}}, true);
  are_equal<many>({{1, 1}, {1, 2}, {1, 2}}, {{1, 2}, {1, 1}, {1, 1}}, false);
  are_equal<many>({{1, 1}, {1, 1}, {2, 1}}, {{1, 1}, {2, 1}, {2, 1}}, false);
  are_equal<many>({{1, 1}, {3, 1}, {1, 2}}, {{1, 2}, {1, 1}, {3, 1}}, true);
  are_equal<many>({{1, 1}, {3, 1}, {1, 2}}, {{1, 2}, {1, 1}, {5, 1}}, false);
}
// A container with such a value is equal to none, so above all not to one that
// has another value there.
CONSTEXPR_20_TEST(unordered_map, compares_a_value_that_nothing_is_equal_to) {
  using map = hs::unordered_map<int, measured>;
  are_equal<map>({{1, {5}}}, {{1, {5}}}, true);
  are_equal<map>({{1, {0}}}, {{1, {5}}}, false);
  are_equal<map>({{1, {0}}}, {{1, {0}}}, false);
  using rows = hs::unordered_multimap<int, measured>;
  are_equal<rows>({{1, {0}}, {1, {5}}}, {{1, {5}}, {1, {6}}}, false);
}
TEST(unordered_map, compares_nan) {
  const double nan = __builtin_nan("");
  are_equal<hs::unordered_map<int, double>>({{1, nan}}, {{1, 2.0}}, false);
  are_equal<hs::unordered_set<double>>({nan}, {2.0}, false);
  are_equal<hs::unordered_multiset<double>>({nan, 2.0}, {2.0, 2.0}, false);
}
