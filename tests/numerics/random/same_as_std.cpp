#include "check.hpp"

#include <headstart/random.hpp>

#include <cstdint>
#include <random>
#include <type_traits>

namespace hs = headstart;

// These only run, because the engines of std don't work in a constant.
namespace {

template <class Ours, class Std>
void compare_numbers(Ours ours, Std theirs, int count = 2000) {
  int different = 0;
  for (int i = 0; i < count; ++i) {
    different += ours() == theirs() ? 0 : 1;
  }
  CHECK_EQ(different, 0);
}

template <class Ours, class Std> void compare_with_numbers() {
  using number = typename Std::result_type;
  static_assert(std::is_same<typename Ours::result_type, number>::value, "");
  CHECK(Ours::min() == Std::min() && Ours::max() == Std::max());
  compare_numbers(Ours(), Std());
  for (const unsigned long long seed : {0ULL, 1ULL, 77ULL, 2147483646ULL}) {
    compare_numbers(Ours(static_cast<number>(seed)),
                    Std(static_cast<number>(seed)));
  }
}
template <class Ours, class Std> void compare_engine() {
  compare_with_numbers<Ours, Std>();
  hs::seed_seq seeds{3, 1, 4, 1, 5, 9, 2, 6};
  std::seed_seq std_seeds{3, 1, 4, 1, 5, 9, 2, 6};
  compare_numbers(Ours(seeds), Std(std_seeds));
}
/// For engines with the modulus 0, which stands for all numbers of their type.
/// libc++ divides by it when the seeds come from an object.
template <class Ours, class Std> void compare_engine_of_all_numbers() {
#ifdef _LIBCPP_VERSION
  compare_with_numbers<Ours, Std>();
#else
  compare_engine<Ours, Std>();
#endif
}

using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

} // namespace

TEST(random, engines_are_the_same_as_std) {
  compare_engine<hs::minstd_rand0, std::minstd_rand0>();
  compare_engine<hs::minstd_rand, std::minstd_rand>();
  compare_engine<hs::mt19937, std::mt19937>();
  compare_engine<hs::mt19937_64, std::mt19937_64>();
  compare_engine<hs::ranlux24_base, std::ranlux24_base>();
  compare_engine<hs::ranlux48_base, std::ranlux48_base>();
  compare_engine<hs::ranlux24, std::ranlux24>();
  compare_engine<hs::ranlux48, std::ranlux48>();
  compare_engine<hs::knuth_b, std::knuth_b>();
}

TEST(random, linear_engines_are_the_same_as_std) {
  compare_engine<hs::linear_congruential_engine<u32, 45, 7, 1009>,
                 std::linear_congruential_engine<u32, 45, 7, 1009>>();
  // With seeds from an object libstdc++ cuts their sum to 16 bits too early.
  compare_numbers(hs::linear_congruential_engine<u16, 45, 7, 1009>(50000),
                  std::linear_congruential_engine<u16, 45, 7, 1009>(50000));
  compare_engine_of_all_numbers<
      hs::linear_congruential_engine<u16, 25173, 13849, 0>,
      std::linear_congruential_engine<u16, 25173, 13849, 0>>();
  compare_engine_of_all_numbers<
      hs::linear_congruential_engine<u32, 1664525, 1013904223, 0>,
      std::linear_congruential_engine<u32, 1664525, 1013904223, 0>>();
  compare_engine_of_all_numbers<
      hs::linear_congruential_engine<u64, 6364136223846793005, 11, 0>,
      std::linear_congruential_engine<u64, 6364136223846793005, 11, 0>>();
}

TEST(random, small_engines_are_the_same_as_std) {
  // Not with 16 bits: until GCC 12 their first seed was too large for that.
  compare_engine<hs::subtract_with_carry_engine<u32, 13, 3, 7>,
                 std::subtract_with_carry_engine<u32, 13, 3, 7>>();
  compare_engine<
      hs::mersenne_twister_engine<u32, 27, 5, 3, 9, 0x5abcdef, 9, 0x7ffffff, 5,
                                  0x1234567, 13, 0x7654321, 16, 69069>,
      std::mersenne_twister_engine<u32, 27, 5, 3, 9, 0x5abcdef, 9, 0x7ffffff, 5,
                                   0x1234567, 13, 0x7654321, 16, 69069>>();
}

TEST(random, adaptors_are_the_same_as_std) {
  compare_engine<hs::independent_bits_engine<hs::minstd_rand, 60, u64>,
                 std::independent_bits_engine<std::minstd_rand, 60, u64>>();
  compare_engine<hs::independent_bits_engine<hs::mt19937, 64, u64>,
                 std::independent_bits_engine<std::mt19937, 64, u64>>();
  compare_engine<hs::independent_bits_engine<hs::ranlux24_base, 5, u16>,
                 std::independent_bits_engine<std::ranlux24_base, 5, u16>>();
  compare_engine<hs::shuffle_order_engine<hs::mt19937, 100>,
                 std::shuffle_order_engine<std::mt19937, 100>>();
  compare_engine<hs::discard_block_engine<hs::mt19937, 700, 650>,
                 std::discard_block_engine<std::mt19937, 700, 650>>();
}

TEST(random, seed_seq_is_the_same_as_std) {
  const hs::seed_seq ours{3, 1, 4, 1, 5, 9, 2, 6, 5, 3};
  std::seed_seq theirs{3, 1, 4, 1, 5, 9, 2, 6, 5, 3};
  int different = 0;
  for (int size = 1; size < 700; ++size) {
    std::uint32_t a[700]{};
    std::uint32_t b[700]{};
    ours.generate(a + 0, a + size);
    theirs.generate(b + 0, b + size);
    for (int i = 0; i < size; ++i) {
      different += a[i] == b[i] ? 0 : 1;
    }
  }
  CHECK_EQ(different, 0);
}
