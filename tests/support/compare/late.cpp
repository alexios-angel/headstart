// A program may compare first and include <compare> later, for example because
// another header does. Then all types get their <=>.
#include <headstart/array.hpp>
#include <headstart/memory.hpp>
#include <headstart/optional.hpp>
#include <headstart/string.hpp>
#include <headstart/tuple.hpp>
#include <headstart/utility.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

template <class T> constexpr bool is_before(const T &a, const T &b) {
  return a < b && !(b < a) && a <= b && b > a;
}
static_assert(is_before(hs::array<int, 1>{1}, hs::array<int, 1>{2}));
static_assert(is_before(hs::pair<int, int>(1, 1), hs::pair<int, int>(1, 2)));
static_assert(is_before(hs::tuple<int>(1), hs::tuple<int>(2)));
static_assert(is_before(hs::optional<int>(), hs::optional<int>(2)));
static_assert(is_before(hs::string_view("a"), hs::string_view("b")));
static_assert(!(hs::tuple<>() < hs::tuple<>()));
constexpr bool use_the_others(const hs::vector<int> &a, const hs::string &b,
                              const hs::unique_ptr<int> &c) {
  return a < a || b < b || c < c || b < "b" || c < nullptr ||
         a.rbegin() < a.rbegin();
}

#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
#include <compare>
static_assert((hs::array<int, 1>{1} <=> hs::array<int, 1>{2}) < 0);
static_assert((hs::pair<int, int>(1, 1) <=> hs::pair<int, int>(1, 2)) < 0);
static_assert((hs::tuple<int>(1) <=> hs::tuple<int>(2)) < 0);
static_assert((hs::tuple<>() <=> hs::tuple<>()) == 0);
static_assert((hs::optional<int>() <=> hs::optional<int>(2)) < 0);
static_assert((hs::optional<int>(1) <=> 2) < 0);
static_assert((hs::optional<int>(1) <=> hs::nullopt) > 0);
static_assert((hs::string_view("a") <=> hs::string_view("b")) < 0);
#endif

#include "check.hpp"

CONSTEXPR_20_TEST(compare, comes_after_the_first_comparison) {
  const hs::vector<int> row = {1, 2};
  const hs::string text = "a";
  const hs::unique_ptr<int> none;
  CHECK(!use_the_others(row, text, none) || text < "b");
#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
  CHECK((row <=> row) == 0 && (row.rbegin() <=> row.rend()) < 0);
  CHECK((text <=> text) == 0 && (text <=> "b") < 0);
  CHECK((none <=> none) == 0 && (none <=> nullptr) == 0);
#endif
}
