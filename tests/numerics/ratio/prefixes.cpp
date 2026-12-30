#include "check.hpp"

#include <headstart/ratio.hpp>

namespace hs = headstart;

namespace {

/// Whether Large is 1 / Small and 1000 times Next.
template <class Large, class Small, class Next> constexpr bool is_step() {
  return hs::ratio_equal_v<Large, hs::ratio_divide<hs::ratio<1>, Small>> &&
         hs::ratio_equal_v<Large, hs::ratio_multiply<Next, hs::ratio<1000>>>;
}

} // namespace

CONSTEXPR_TEST(ratio, prefixes) {
  CHECK_EQ(hs::deca::num, 10);
  CHECK((hs::ratio_equal_v<hs::deci, hs::ratio<1, 10>>));
  CHECK_EQ(hs::hecto::num, 100);
  CHECK((hs::ratio_equal_v<hs::centi, hs::ratio<1, 100>>));
  CHECK(is_step<hs::kilo, hs::milli, hs::ratio<1>>());
  CHECK(is_step<hs::mega, hs::micro, hs::kilo>());
  CHECK(is_step<hs::giga, hs::nano, hs::mega>());
  CHECK(is_step<hs::tera, hs::pico, hs::giga>());
  CHECK(is_step<hs::peta, hs::femto, hs::tera>());
  CHECK(is_step<hs::exa, hs::atto, hs::peta>());
}
