// What C++20 and later added works in C++17 as well.
#include "check.hpp"

#include <headstart/type_traits.hpp>

namespace hs = headstart;

namespace {
struct base {};
struct derived : base {};
enum class scoped {};
enum plain {};
} // namespace
int apply(int);

static_assert(hs::is_same_v<hs::remove_cvref_t<const int &>, int>);
static_assert(hs::is_same_v<hs::type_identity_t<int>, int>);
static_assert(hs::is_bounded_array_v<int[3]>);
static_assert(!hs::is_bounded_array_v<int[]>);
static_assert(hs::is_unbounded_array_v<int[]>);
static_assert(!hs::is_unbounded_array_v<int>);
static_assert(hs::is_scoped_enum_v<scoped>);
static_assert(!hs::is_scoped_enum_v<plain>);
static_assert(hs::is_nothrow_convertible_v<int, long>);
static_assert(!hs::is_nothrow_convertible_v<base, int>);

static_assert(hs::is_same_v<hs::common_type_t<char, long, int>, long>);
static_assert(hs::is_same_v<hs::common_type_t<derived *, base *>, base *>);
static_assert(
    hs::is_same_v<hs::common_reference_t<int &, const int &>, const int &>);
static_assert(
    hs::is_same_v<hs::common_reference_t<int &&, int &>, const int &>);
static_assert(hs::is_same_v<hs::common_reference_t<const int &&, const int &>,
                            const int &>);
static_assert(
    hs::is_same_v<hs::common_reference_t<int &, const int &&>, const int &>);
static_assert(hs::is_same_v<hs::common_reference_t<derived &, base &>, base &>);
static_assert(hs::is_same_v<hs::common_reference_t<int, long>, long>);

static_assert(hs::is_same_v<hs::invoke_result_t<decltype(apply), int>, int>);
static_assert(
    hs::is_same_v<hs::invoke_result_t<int base::*, const base &>, const int &>);
static_assert(hs::is_invocable_r_v<void, decltype(apply), short>);
static_assert(!hs::is_invocable_r_v<int *, decltype(apply), int>);

static_assert(hs::is_same_v<hs::make_signed_t<unsigned long>, long>);
static_assert(
    hs::is_same_v<hs::make_unsigned_t<const char>, const unsigned char>);
static_assert(
    hs::is_same_v<hs::make_unsigned_t<long long>, unsigned long long>);
static_assert(hs::is_same_v<hs::underlying_type_t<scoped>, int>);

CONSTEXPR_TEST(type_traits, newer) {
  CHECK(hs::conjunction_v<>);
  CHECK(!hs::conjunction_v<hs::true_type, hs::false_type>);
  CHECK(hs::disjunction_v<hs::false_type, hs::true_type>);
  CHECK(hs::negation_v<hs::false_type>);
}
static_assert(hs::is_same_v<hs::conditional_t<true, int, char>, int>);

static_assert(hs::is_constant_evaluated());
TEST(type_traits, is_constant_evaluated) {
  CHECK(!hs::is_constant_evaluated()); // It is what tells both apart.
}
