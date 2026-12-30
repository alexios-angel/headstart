// All of Headstart, in a program that finds no header of the compiler either.
#include "alone.hpp"
#include <headstart/headstart.hpp>

#if __has_include(<initializer_list>) || __has_include(<stddef.h>)
#error "this has to be compiled with -nostdinc and -nostdinc++"
#endif

namespace {

constexpr int sum(headstart::initializer_list<int> numbers) {
  int all = 0;
  for (const int number : numbers) {
    all += number;
  }
  return all + static_cast<int>(numbers.size());
}
static_assert(sum({1, 2, 3}) == 9 && sum({}) == 0);

#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
using headstart::partial_ordering;
using headstart::strong_ordering;
using headstart::weak_ordering;

struct point {
  int x, y;
  friend auto operator<=>(const point &, const point &) = default;
};

template <class Order>
constexpr bool is_right(Order less, Order equal, Order more) {
  return less < 0 && less <= 0 && less != 0 && !(less > 0) && !(less >= 0) &&
         0 > less && 0 >= less && !(0 < less) && !(0 <= less) && //
         equal == 0 && equal <= 0 && equal >= 0 && !(equal < 0) &&
         !(equal > 0) && 0 == equal && 0 <= equal && 0 >= equal && //
         more > 0 && more >= 0 && more != 0 && !(more < 0) && !(more <= 0) &&
         0 < more && 0 <= more && !(0 > more) && !(0 >= more) && //
         less != equal && equal != more && less == less &&
         (0 <=> less) == more && (less <=> 0) == less && (0 <=> equal) == equal;
}
constexpr bool orderings_are_right() {
  const auto none = partial_ordering::unordered;
  return is_right(strong_ordering::less, strong_ordering::equal,
                  strong_ordering::greater) &&
         is_right(weak_ordering::less, weak_ordering::equivalent,
                  weak_ordering::greater) &&
         is_right(partial_ordering::less, partial_ordering::equivalent,
                  partial_ordering::greater) &&
         !(none < 0) && !(none <= 0) && !(none == 0) && !(none > 0) &&
         !(none >= 0) && none != 0 && (0 <=> none) == none &&
         partial_ordering(strong_ordering::less) == partial_ordering::less &&
         weak_ordering(strong_ordering::equal) == weak_ordering::equivalent &&
         partial_ordering(weak_ordering::greater) == partial_ordering::greater;
}
static_assert(orderings_are_right());

void orderings() {
  CHECK(orderings_are_right());
  const int small = alone::hidden(1);
  const double number = alone::hidden(2.5);
  CHECK((small <=> 2) < 0 && (small <=> 1) == 0 && (small <=> 0) > 0);
  CHECK((number <=> 2.5) == 0 && (number <=> __builtin_nan("")) != 0);
  CHECK((point{small, 5} <=> point{1, 4}) > 0 && point{small, 5} < point{2, 0});
  CHECK(headstart::string("ab") < headstart::string("b"));
  CHECK((headstart::string("ab") <=> headstart::string("ab")) == 0);
}
#else
void orderings() {}
#endif

} // namespace

int main() {
  orderings();
  CHECK(sum({1, alone::hidden(2), 3}) == 9);
  headstart::vector<int> numbers = {3, 1, 2};
  headstart::sort(numbers.begin(), numbers.end());
  CHECK(numbers == headstart::vector<int>({1, 2, 3}));
  return alone::wrong;
}
