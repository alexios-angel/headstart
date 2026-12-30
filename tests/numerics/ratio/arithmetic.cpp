#include "check.hpp"

#include <headstart/ratio.hpp>

namespace hs = headstart;

namespace {

constexpr long long most = 9'223'372'036'854'775'807; // 7 divides it

template <class R> constexpr bool is(long long num, long long den) {
  return R::num == num && R::den == den &&
         hs::is_same_v<typename R::type, hs::ratio<R::num, R::den>>;
}

} // namespace

CONSTEXPR_TEST(ratio, in_lowest_terms) {
  CHECK(is<hs::ratio<3>>(3, 1));
  CHECK(is<hs::ratio<6, 8>>(3, 4));
  CHECK(is<hs::ratio<-6, 8>>(-3, 4));
  CHECK(is<hs::ratio<6, -8>>(-3, 4));
  CHECK(is<hs::ratio<-6, -8>>(3, 4));
  CHECK(is<hs::ratio<0, 5>>(0, 1));
  CHECK(is<hs::ratio<0, -5>>(0, 1));
  CHECK(is<hs::ratio<most, most>>(1, 1));
  CHECK(is<hs::ratio<most, -most>>(-1, 1));
  CHECK(is<hs::ratio<-most, 7>>(-most / 7, 1));
  CHECK(is<hs::ratio<1, -most>>(-1, most));
}

CONSTEXPR_TEST(ratio, add) {
  CHECK(is<hs::ratio_add<hs::ratio<1, 4>, hs::ratio<1, 12>>>(1, 3));
  CHECK(is<hs::ratio_add<hs::ratio<1, 3>, hs::ratio<1, 6>>>(1, 2));
  CHECK(is<hs::ratio_add<hs::ratio<-1, 3>, hs::ratio<1, 3>>>(0, 1));
  CHECK(is<hs::ratio_add<hs::ratio<0>, hs::ratio<0>>>(0, 1));
  CHECK(is<hs::ratio_add<hs::ratio<-5, 6>, hs::ratio<-4, 15>>>(-11, 10));
  CHECK(is<hs::ratio_add<hs::ratio<1, most>, hs::ratio<1, most>>>(2, most));
  CHECK(is<hs::ratio_add<hs::ratio<most - 1>, hs::ratio<1>>>(most, 1));
  CHECK(is<hs::ratio_add<hs::atto, hs::atto>>(1, 500'000'000'000'000'000));
}

CONSTEXPR_TEST(ratio, subtract) {
  CHECK(is<hs::ratio_subtract<hs::ratio<1, 4>, hs::ratio<1, 12>>>(1, 6));
  CHECK(is<hs::ratio_subtract<hs::ratio<1, 6>, hs::ratio<1, 3>>>(-1, 6));
  CHECK(is<hs::ratio_subtract<hs::ratio<-1, 2>, hs::ratio<-1, 2>>>(0, 1));
  CHECK(is<hs::ratio_subtract<hs::ratio<1 - most>, hs::ratio<1>>>(-most, 1));
}

CONSTEXPR_TEST(ratio, multiply) {
  CHECK(is<hs::ratio_multiply<hs::ratio<1, 3>, hs::ratio<3, 2>>>(1, 2));
  CHECK(is<hs::ratio_multiply<hs::ratio<-4, 9>, hs::ratio<15, 14>>>(-10, 21));
  CHECK(is<hs::ratio_multiply<hs::ratio<0>, hs::ratio<5, 7>>>(0, 1));
  CHECK(is<hs::ratio_multiply<hs::atto, hs::exa>>(1, 1));
  CHECK(is<hs::ratio_multiply<hs::ratio<most, 2>, hs::ratio<2, most>>>(1, 1));
  CHECK(is<hs::ratio_multiply<hs::ratio<1, most>, hs::ratio<most, 2>>>(1, 2));
}

CONSTEXPR_TEST(ratio, divide) {
  CHECK(is<hs::ratio_divide<hs::ratio<1, 3>, hs::ratio<2, 3>>>(1, 2));
  CHECK(is<hs::ratio_divide<hs::ratio<1, 3>, hs::ratio<-2, 3>>>(-1, 2));
  CHECK(is<hs::ratio_divide<hs::ratio<0>, hs::ratio<-2, 3>>>(0, 1));
  CHECK(is<hs::ratio_divide<hs::atto, hs::atto>>(1, 1));
  CHECK(is<hs::ratio_divide<hs::ratio<3600>, hs::ratio<60>>>(60, 1));
}

#ifdef __SIZEOF_INT128__
// 25'000'000'000'000'000'015 - 25'000'000'000'000'000'011, above 15 * 2^31.
CONSTEXPR_TEST(ratio, large_numbers_cancel) {
  using left = hs::ratio<5'000'000'000'000'000'003, 6'442'450'944>;
  using right = hs::ratio<8'333'333'333'333'333'337, 10'737'418'240>;
  CHECK(is<hs::ratio_subtract<left, right>>(1, 8'053'063'680));
  CHECK(is<hs::ratio_subtract<right, left>>(-1, 8'053'063'680));
}
#endif
