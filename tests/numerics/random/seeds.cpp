#include "check.hpp"

#include <headstart/random.hpp>

namespace hs = headstart;

namespace {

/// Gives the same number as each seed.
struct same_seed {
  unsigned value;
  template <class Iterator>
  constexpr void generate(Iterator begin, Iterator end) const {
    for (; begin != end; ++begin) {
      *begin = value;
    }
  }
};

/// Gives these numbers.
template <int Size> struct given_seeds {
  unsigned row[Size];
  constexpr void generate(unsigned *begin, unsigned *end) const {
    for (const unsigned *from = row; begin != end; ++begin, ++from) {
      *begin = *from;
    }
  }
};

/// Whether seed() makes an engine as good as new, with each kind of seed.
template <class Engine> constexpr bool can_begin_again() {
  Engine used(7);
  used.discard(1000);
  Engine other = used;
  const bool copied = used == other && !(used != other);
  other.seed(7);
  const bool moved = used != other && other == Engine(7);
  other();
  other.seed();
  const same_seed source{12345};
  used.seed(source);
  return copied && moved && other == Engine() && used == Engine(source) &&
         used != other;
}
/// Whether discard() is the same as taking the numbers.
template <class Engine> constexpr bool can_skip(unsigned long long count) {
  Engine a;
  Engine b;
  a();
  b();
  a.discard(count);
  for (unsigned long long i = 0; i < count; ++i) {
    b();
  }
  return a == b && a() == b();
}

} // namespace

CONSTEXPR_TEST(random, engines_begin_again) {
  CHECK(can_begin_again<hs::minstd_rand>());
  CHECK(can_begin_again<hs::ranlux48_base>());
  CHECK(can_begin_again<hs::knuth_b>());
}
CONSTEXPR_TEST(random, mt19937_begins_again) {
  CHECK(can_begin_again<hs::mt19937>());
  CHECK(can_begin_again<hs::mt19937_64>());
}
CONSTEXPR_TEST(random, ranlux_begins_again) {
  CHECK(can_begin_again<hs::ranlux24>());
  CHECK((can_begin_again<hs::independent_bits_engine<hs::minstd_rand, 40,
                                                     unsigned long long>>()));
}
CONSTEXPR_TEST(random, discard) {
  CHECK(can_skip<hs::mt19937>(0));
  CHECK(can_skip<hs::mt19937>(623));
  CHECK(can_skip<hs::mt19937>(624));
  CHECK(can_skip<hs::mt19937>(3000));
  CHECK(can_skip<hs::minstd_rand0>(1000));
  CHECK(can_skip<hs::ranlux24>(100));
  CHECK(can_skip<hs::knuth_b>(100));
}

// A state in which all numbers are 0 would never change. The standard says what
// comes in its place.
CONSTEXPR_TEST(random, seeds_that_are_all_0) {
  const same_seed zeros{0};
  CHECK_EQ(hs::minstd_rand(zeros)(), 48271U);
  CHECK_EQ(hs::minstd_rand(0)(), 48271U);
  CHECK_EQ(hs::minstd_rand(2147483647)(), 48271U);
  CHECK(hs::mt19937(zeros)() != 0);
  CHECK(hs::ranlux24_base(zeros)() == 0xffffff);
  CHECK(hs::ranlux24_base(0) == hs::ranlux24_base(19780503));
}

namespace {
using small_twister =
    hs::mersenne_twister_engine<unsigned, 32, 3, 2, 31, 0x9908b0df, 11,
                                0xffffffff, 7, 0x9d2c5680, 15, 0xefc60000, 18,
                                1812433253>;
} // namespace
// The lower bits of the first number don't count.
CONSTEXPR_TEST(random, seeds_that_are_nearly_all_0) {
  const given_seeds<3> nearly{{5, 0, 0}};
  const given_seeds<3> instead{{0x80000000, 0, 0}};
  CHECK(small_twister(nearly) == small_twister(instead));
}
CONSTEXPR_TEST(random, states_that_differ_in_their_place) {
  hs::mt19937 a;
  a();
  hs::mt19937 b = a;
  b();
  CHECK(a != b);
}

// The state of one begins 1 number later than that of the other, so that they
// keep different numbers, and go on with the same ones.
CONSTEXPR_TEST(random, equal_states_that_look_different) {
  const given_seeds<3> first{{0x80000000, 5, 6}};
  // The next one by hand: 0x80000000 and the lower bits of 5, shifted, with the
  // number of the mask because 5 is odd, and with 6.
  const unsigned next = 6U ^ (0x80000005U >> 1U) ^ 0x9908b0dfU;
  const given_seeds<3> second{{5, 6, next}};
  small_twister a(first);
  const small_twister b(second);
  CHECK(a != b);
  a();
  CHECK(a == b);
  CHECK(b == a);
  a();
  CHECK(a != b);
}

// The product takes 128 bits, and the sum needs a carry into the upper half.
CONSTEXPR_TEST(random, linear_engine_with_a_large_modulus) {
  constexpr unsigned long long modulus = ~0ULL - 58;
  hs::linear_congruential_engine<unsigned long long, 6364136223846793005U,
                                 modulus - 1, modulus>
      engine;
  CHECK_EQ(engine(), 6364136223846793004U);
  CHECK_EQ(engine(), 1571739568565916326U);
}

// 0 - 65,535 - 1 is 0 with 16 bits, and still less than nothing.
CONSTEXPR_TEST(random, carry_of_a_type_without_a_spare_bit) {
  const given_seeds<2> seeds{{65535, 0}};
  hs::subtract_with_carry_engine<unsigned short, 16, 1, 2> engine(seeds);
  CHECK_EQ(engine(), 0);
  CHECK_EQ(engine(), 65535);
  CHECK_EQ(engine(), 65534);
}

CONSTEXPR_20_TEST(random, seed_seq) {
  const hs::seed_seq seeds{1, 2, 3, 4, 5};
  CHECK_EQ(seeds.size(), 5U);
  unsigned row[4]{};
  seeds.generate(row + 0, row + 4);
  CHECK_EQ(row[0], 3949067099U);
  CHECK_EQ(row[3], 2938657729U);
  unsigned copy[5]{};
  seeds.param(copy + 0);
  CHECK(copy[0] == 1 && copy[4] == 5);
}
CONSTEXPR_20_TEST(random, seed_seq_of_nothing) {
  const hs::seed_seq none;
  CHECK_EQ(none.size(), 0U);
  unsigned row[1] = {7};
  none.generate(row + 0, row + 0);
  CHECK_EQ(row[0], 7U);
  none.generate(row + 0, row + 1);
  CHECK_EQ(row[0], 3344521480U);
}
// More seeds than the first block has room for.
CONSTEXPR_20_TEST(random, long_seed_seq) {
  unsigned long long many[40]{};
  for (int i = 0; i < 40; ++i) {
    many[i] = (1ULL << 40U) + static_cast<unsigned long long>(i + 1);
  }
  const hs::seed_seq seeds(many + 0, many + 40);
  CHECK_EQ(seeds.size(), 40U);
  unsigned long long copy[40]{};
  seeds.param(copy + 0);
  CHECK(copy[0] == 1 && copy[8] == 9 && copy[39] == 40);
}
