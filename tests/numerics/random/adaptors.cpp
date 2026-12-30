#include "check.hpp"

#include <headstart/random.hpp>

namespace hs = headstart;

namespace {

/// Counts from Low to High, and begins again.
template <unsigned long long Low, unsigned long long High> struct counter {
  using result_type = unsigned long long;
  constexpr counter() = default;
  constexpr explicit counter(result_type value) : next(value) {}
  static constexpr result_type min() { return Low; }
  static constexpr result_type max() { return High; }
  constexpr result_type operator()() {
    const result_type result = next;
    next = next == High ? Low : next + 1;
    return result;
  }
  constexpr void discard(unsigned long long count) {
    for (; count > 0; --count) {
      (*this)();
    }
  }
  friend constexpr bool operator==(const counter &a, const counter &b) {
    return a.next == b.next;
  }
  result_type next = Low;
};

/// The first number of W bits that is made of 10, 11, 12, ...
template <class Engine, hs::size_t W> constexpr unsigned long long make_bits() {
  hs::independent_bits_engine<Engine, W, unsigned long long> engine(Engine(10));
  return engine();
}

} // namespace

CONSTEXPR_TEST(random, discard_block_engine) {
  hs::discard_block_engine<counter<0, 99>, 5, 2> engine;
  CHECK_EQ(engine(), 0U);
  CHECK_EQ(engine(), 1U);
  CHECK_EQ(engine(), 5U);
  CHECK_EQ(engine(), 6U);
  CHECK_EQ(engine(), 10U);
  CHECK_EQ(engine.base().next, 11U);
  CHECK(engine.min() == 0 && engine.max() == 99);
}

CONSTEXPR_TEST(random, independent_bits_of_whole_bits) {
  // 4 bits from each number, and then 3 numbers for 10 bits: 3, 3 and 4.
  CHECK_EQ((make_bits<counter<0, 15>, 4>()), 10U);
  CHECK_EQ((make_bits<counter<0, 15>, 8>()), 0xabU);
  CHECK_EQ((make_bits<counter<0, 15>, 10>()), (2U << 7U) | (3U << 4U) | 12U);
  CHECK_EQ((make_bits<counter<0, 15>, 64>()), 0xabcdef0123456789U);
}
CONSTEXPR_TEST(random, independent_bits_leave_numbers_out) {
  // Of 0 to 10 only the first 8 count, and 10 comes first.
  CHECK_EQ((make_bits<counter<0, 10>, 3>()), 0U);
  // Counted from the smallest number, 10 is 7.
  CHECK_EQ((make_bits<counter<3, 13>, 3>()), 7U);
}
// 6 bits are two numbers of 3 bits, unless that leaves out more than 4 of the
// first 8. Then they are three of 2 bits.
CONSTEXPR_TEST(random, independent_bits_take_one_more) {
  CHECK_EQ((make_bits<counter<0, 11>, 6>()), 1U);
  CHECK_EQ((make_bits<counter<0, 12>, 6>()), (2U << 4U) | (3U << 2U) | 0U);
  CHECK_EQ((make_bits<counter<0, 13>, 6>()), (2U << 4U) | (3U << 2U) | 0U);
}
// 2 bits from a number below 12, and 3 from one below 8.
CONSTEXPR_TEST(random, independent_bits_of_two_sizes) {
  CHECK_EQ((make_bits<counter<0, 12>, 5>()), (2U << 3U) | 0U);
}
CONSTEXPR_TEST(random, independent_bits_of_all_bits) {
  using all = counter<0, ~0ULL>;
  CHECK_EQ((make_bits<all, 64>()), 10U);
  CHECK_EQ((make_bits<all, 1>()), 0U);
  hs::independent_bits_engine<hs::mt19937_64, 64, unsigned long long> same;
  hs::mt19937_64 engine;
  CHECK(same() == engine() && same() == engine());
  CHECK(same.min() == 0 && same.max() == ~0ULL);
}

CONSTEXPR_TEST(random, shuffle_order_engine) {
  // It keeps 0 to 3, and the last number is 4 of 0 to 7: number 2 is next.
  hs::shuffle_order_engine<counter<0, 7>, 4> engine;
  CHECK_EQ(engine(), 2U);
  // Then 2 of 0 to 7: number 1, and 0 after that.
  CHECK_EQ(engine(), 1U);
  CHECK_EQ(engine(), 0U);
  CHECK_EQ(engine.base().next, 0U);
}
// The product of the last number and K needs more than 64 bits.
CONSTEXPR_TEST(random, shuffle_order_of_large_numbers) {
  constexpr unsigned long long top = 1ULL << 63U;
  hs::shuffle_order_engine<counter<0, ~0ULL>, 4> all(
      counter<0, ~0ULL>(top - 4));
  CHECK_EQ(all(), top - 2);
  hs::shuffle_order_engine<counter<1, ~0ULL - 1>, 4> most(
      counter<1, ~0ULL - 1>(top - 4));
  CHECK_EQ(most(), top - 2);
  hs::shuffle_order_engine<counter<1, ~0ULL - 1>, 4> below(
      counter<1, ~0ULL - 1>(top - 5));
  CHECK_EQ(below(), top - 4);
}
