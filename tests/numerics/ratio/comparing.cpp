#include "check.hpp"

#include <headstart/ratio.hpp>

namespace hs = headstart;

namespace {

constexpr long long most = 9'223'372'036'854'775'807;

/// Whether all six comparisons say that A < B.
template <class A, class B> constexpr bool is_less() {
  return hs::ratio_less_v<A, B> && !hs::ratio_less_v<B, A> &&
         hs::ratio_less_equal_v<A, B> && !hs::ratio_less_equal_v<B, A> &&
         hs::ratio_greater_v<B, A> && !hs::ratio_greater_v<A, B> &&
         hs::ratio_greater_equal_v<B, A> && !hs::ratio_greater_equal_v<A, B> &&
         hs::ratio_not_equal_v<A, B> && !hs::ratio_equal_v<A, B>;
}

template <class A, class B> constexpr bool is_equal() {
  return !hs::ratio_less_v<A, B> && !hs::ratio_less_v<B, A> &&
         hs::ratio_less_equal_v<A, B> && hs::ratio_less_equal_v<B, A> &&
         !hs::ratio_greater_v<A, B> && !hs::ratio_greater_v<B, A> &&
         hs::ratio_greater_equal_v<A, B> && hs::ratio_greater_equal_v<B, A> &&
         !hs::ratio_not_equal_v<A, B> && hs::ratio_equal_v<A, B>;
}

} // namespace

CONSTEXPR_TEST(ratio, less) {
  CHECK(is_less<hs::ratio<1, 3>, hs::ratio<1, 2>>());
  CHECK(is_less<hs::ratio<-1, 2>, hs::ratio<-1, 3>>());
  CHECK(is_less<hs::ratio<-1, 3>, hs::ratio<1, 2>>());
  CHECK(is_less<hs::ratio<-1, 3>, hs::ratio<0>>());
  CHECK(is_less<hs::ratio<0>, hs::ratio<1, 3>>());
  CHECK(is_less<hs::ratio<2>, hs::ratio<7, 3>>());
  CHECK(is_less<hs::ratio<7, 3>, hs::ratio<3>>());
  CHECK(is_less<hs::ratio<-7, 3>, hs::ratio<-2>>());
  CHECK(is_less<hs::ratio<-3>, hs::ratio<-7, 3>>());
  CHECK(is_less<hs::ratio<8, 3>, hs::ratio<11, 4>>());
}

CONSTEXPR_TEST(ratio, less_with_large_numbers) {
  CHECK(is_less<hs::atto, hs::exa>());
  CHECK(is_less<hs::ratio<most - 1, most>, hs::ratio<1>>());
  CHECK(is_less<hs::ratio<most - 2, most - 1>, hs::ratio<most - 1, most>>());
  CHECK(is_less<hs::ratio<most, most - 1>, hs::ratio<most - 1, most - 2>>());
  CHECK(is_less<hs::ratio<-most, most - 1>, hs::ratio<1 - most, most>>());
  CHECK(is_less<hs::ratio<-most>, hs::ratio<1 - most>>());
}

// The largest numbers of Fibonacci, where the comparison needs all 90 steps.
CONSTEXPR_TEST(ratio, less_in_many_steps) {
  using below = hs::ratio<7'540'113'804'746'346'429, 4'660'046'610'375'530'309>;
  using above = hs::ratio<4'660'046'610'375'530'309, 2'880'067'194'370'816'120>;
  CHECK(is_less<below, above>());
}

CONSTEXPR_TEST(ratio, equal) {
  CHECK(is_equal<hs::ratio<1, 3>, hs::ratio<2, 6>>());
  CHECK(is_equal<hs::ratio<-1, 3>, hs::ratio<2, -6>>());
  CHECK(is_equal<hs::ratio<0>, hs::ratio<0, 7>>());
  CHECK(is_equal<hs::ratio<most, 7>, hs::ratio<most / 7>>());
}

CONSTEXPR_TEST(ratio, comparisons_are_types) {
  CHECK(
      hs::is_same_v<hs::ratio_less<hs::milli, hs::kilo>::type, hs::true_type>);
  CHECK(hs::is_same_v<hs::ratio_equal<hs::milli, hs::kilo>::type,
                      hs::false_type>);
}
