// The numbers of <random> and <cmath>. Neither needs a function of a C library.
#include "../../../systems/start/alone/alone.hpp"

#include <headstart/cmath.hpp>
#include <headstart/random.hpp>

namespace hs = headstart;
using alone::hidden;

namespace {

void check_functions() {
  CHECK(hs::exp(hidden(1.0)) == 0x1.5bf0a8b145769p+1);
  CHECK(hs::log(hidden(10.0)) == 0x1.26bb1bbb55516p+1);
  CHECK(hs::sin(hidden(1.0)) == 0x1.aed548f090ceep-1);
  CHECK(hs::pow(hidden(2.0), 0.5) == 0x1.6a09e667f3bcdp+0);
  CHECK(hs::sqrt(hidden(2.0F)) == 0x1.6a09e6p+0F);
  CHECK(hs::fmod(hidden(-7.5), 2.0) == -1.5);
  CHECK(hs::floor(hidden(-0.5)) == -1);
  CHECK(hs::tgamma(hidden(5.0)) == 24);
}

void check_distributions() {
  hs::mt19937 random;
  random.seed(hidden(hs::mt19937::default_seed));
  hs::normal_distribution<double> height(5.0, 2.0);
  CHECK(height(random) == 0x1.51384491bd877p+2);

  hs::minstd_rand small;
  small.discard(9999);
  CHECK(small() == 399268537);
  hs::uniform_int_distribution<int> die(1, 6);
  hs::uniform_int_distribution<long long> large(0, hidden(1000000000000));
  hs::poisson_distribution<int> calls(hidden(100.0));
  hs::binomial_distribution<long long> heads(hidden(1000000000), 0.5);
  for (int i = 0; i < 1000; ++i) {
    const int number = die(small);
    CHECK(number >= 1 && number <= 6);
    CHECK(large(small) <= 1000000000000);
    CHECK(calls(small) < 200);
    CHECK(heads(small) > 499000000);
  }
}

} // namespace

int main() {
  check_functions();
  check_distributions();
  return alone::wrong;
}
