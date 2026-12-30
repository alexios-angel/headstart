#include "check.hpp"
#include "listed.hpp"

#include <headstart/cstdint.hpp>
#include <headstart/limits.hpp>
#include <headstart/random.hpp>

namespace hs = headstart;

namespace {

constexpr unsigned long long all_ones = ~0ULL;

/// More different numbers than 2^32, and not a power of 2.
using odd_engine =
    hs::linear_congruential_engine<unsigned long long, 16807, 0, 1099511627689>;

/// Whether an engine's first numbers become these, from `a` to `b`.
template <class Engine, class T, hs::size_t Count>
constexpr bool becomes(T a, T b, const T (&numbers)[Count]) {
  Engine engine;
  hs::uniform_int_distribution<T> distribution(a, b);
  for (const T number : numbers) {
    if (distribution(engine) != number) {
      return false;
    }
  }
  return true;
}

using whole = hs::int_least64_t;
constexpr whole lowest = (hs::numeric_limits<whole>::min)();
constexpr whole largest = (hs::numeric_limits<whole>::max)();
constexpr int largest_int = 0x7fffffff;

} // namespace

// These numbers are a promise: no version of the library may give others. They
// are from a program that isn't made of this library.
CONSTEXPR_TEST(random, whole_numbers_from_32_bits) {
  using engine = hs::mt19937;
  CHECK((becomes<engine>(0, 99, {81, 13, 90, 83, 12, 96})));
  CHECK((becomes<engine>(-5, 5, {3, -4, 4, 4, -4, 5})));
  CHECK((becomes<engine>(
      0, largest_int,
      {1749605806, 290934651, 1945173367, 1793167292, 272702102, 2080627695})));
  CHECK((becomes<engine, whole>(lowest, largest,
                                {5805627399050534646, 7485539959361970041,
                                 -6880878813412608033, 7625438616492552161,
                                 2441597211547797803, -7424069208958917083})));
  CHECK((becomes<engine, whole>(0, 8589934592,
                                {4161255391, 5618534699, 2350294565, 809094426,
                                 8559360016, 3117454609})));
}
CONSTEXPR_TEST(random, whole_numbers_from_64_bits) {
  using engine = hs::mt19937_64;
  CHECK((becomes<engine>(0, 99, {78, 25, 71, 94, 1, 40})));
  CHECK((becomes<engine>(-5, 5, {3, -3, 2, 5, -5, -1})));
  CHECK((becomes<engine>(
      0, largest_int,
      {1689685134, 537902435, 1526154843, 2032953622, 41384282, 869520735})));
  CHECK((becomes<engine, whole>(lowest, largest,
                                {5290912749423341222, -4602825296687132900,
                                 3886198244663121912, 8239566610293658514,
                                 -8867883758287036212, -1754245796534848810})));
  CHECK((becomes<engine, whole>(0, 8589934592,
                                {6758740538, 2151609743, 6104619374, 8131814491,
                                 165537129, 3478082940})));
}
CONSTEXPR_TEST(random, whole_numbers_from_a_linear_engine) {
  using engine = hs::minstd_rand;
  CHECK((becomes<engine>(0, 99, {0, 8, 60, 89, 96, 18})));
  CHECK((becomes<engine>(-5, 5, {-5, -5, 1, 4, 5, -3})));
  CHECK((becomes<engine>(
      0, largest_int,
      {182605793, 1596680830, 1203428206, 914937184, 1842513779, 1105724093})));
  CHECK((becomes<engine, whole>(lowest, largest,
                                {-8831229081431019645, -6848465233323983944,
                                 -1182840056518313942, 2685060518717349888,
                                 2359857604239684140, 4148200897313241944})));
  CHECK((becomes<engine, whole>(0, 8589934592,
                                {182605793, 8357171574, 5149683796, 3744164476,
                                 1203428206, 6033498440})));
}
CONSTEXPR_TEST(random, whole_numbers_from_an_odd_engine) {
  CHECK((becomes<odd_engine>(0, 99, {0, 0, 31, 64, 39, 73})));
  CHECK((becomes<odd_engine>(
      0, largest_int,
      {32, 552789, 683982385, 1384493583, 849528518, 1588136380})));
  CHECK((becomes<odd_engine, whole>(
      lowest, largest,
      {-9223372036572300560, -3359393244430134722, -1940119342093186215,
       -8011729000772149217, -814616974136463569, 4613131186808186843})));
}

// 2^32 numbers for 3 * 2^30 results. The fraction behind the point is less than
// 2^30 for those that are too many, such as 0 and 4.
CONSTEXPR_TEST(random, too_many_bits_are_left_out) {
  const unsigned long long numbers[] = {0, 4, 1, 3};
  listed<0xffffffff> words{numbers};
  hs::uniform_int_distribution<unsigned> distribution(0, 0xbfffffff);
  CHECK_EQ(distribution(words), 0U);
  CHECK_EQ(words.next, numbers + 3);
  CHECK_EQ(distribution(words), 2U);
}
CONSTEXPR_TEST(random, too_many_of_64_bits_are_left_out) {
  const unsigned long long numbers[] = {0, 4, 1, 3};
  listed<all_ones> words{numbers};
  hs::uniform_int_distribution<unsigned long long> distribution(
      0, 0xbfffffffffffffff);
  CHECK_EQ(distribution(words), 0U);
  CHECK_EQ(words.next, numbers + 3);
  CHECK_EQ(distribution(words), 2U);
}
// Of the numbers 0 to 9 each of 3 results gets 3, side by side.
CONSTEXPR_TEST(random, too_many_digits_are_left_out) {
  const unsigned long long numbers[] = {9, 8, 0, 2, 3};
  listed<9> digits{numbers};
  hs::uniform_int_distribution<int> distribution(10, 12);
  CHECK_EQ(distribution(digits), 12);
  CHECK_EQ(digits.next, numbers + 2);
  CHECK_EQ(distribution(digits), 10);
  CHECK_EQ(distribution(digits), 10);
  CHECK_EQ(distribution(digits), 11);
}

// 9 doesn't say whether the first digit is 0 or 1, and 15, and later 145, are
// too large.
CONSTEXPR_TEST(random, large_numbers_from_digits) {
  const unsigned long long numbers[] = {9, 4, 5, 0, 7, 3, 4, 4, 5, 7, 4, 4};
  listed<9> digits{numbers};
  hs::uniform_int_distribution<int> distribution(0, 144);
  CHECK_EQ(distribution(digits), 73);
  CHECK_EQ(digits.next, numbers + 6);
  CHECK_EQ(distribution(digits), 144);
  CHECK_EQ(digits.next, numbers + 12);
}
// There are 3 * 2^62 numbers. The first sum here is 2^64, which is 0 again.
CONSTEXPR_TEST(random, sums_above_64_bits_are_left_out) {
  const unsigned long long numbers[] = {0x6000000000000000, 0x4000000000000000,
                                        0, 5};
  listed<0xbfffffffffffffff> words{numbers};
  hs::uniform_int_distribution<unsigned long long> distribution;
  CHECK_EQ(distribution(words), 5U);
  CHECK_EQ(words.next, numbers + 4);
}

CONSTEXPR_TEST(random, one_whole_number) {
  hs::minstd_rand random;
  hs::uniform_int_distribution<signed char> distribution(-7, -7);
  CHECK_EQ(distribution(random), -7);
  CHECK_EQ(distribution(random), -7);
  // Each of them takes a number from the engine.
  hs::minstd_rand other;
  other.discard(2);
  CHECK(random == other);
}
CONSTEXPR_TEST(random, bounds_of_whole_numbers) {
  const hs::uniform_int_distribution distribution(-3, 8);
  CHECK(distribution.a() == -3 && distribution.b() == 8);
  CHECK((distribution.min)() == -3 && (distribution.max)() == 8);
  const hs::uniform_int_distribution<short> all;
  CHECK((all.min)() == 0 && (all.max)() == 0x7fff);
  const hs::uniform_int_distribution<short> above(5);
  CHECK((above.min)() == 5 && (above.max)() == 0x7fff);
}

CONSTEXPR_TEST(random, real_numbers) {
  hs::mt19937 random;
  hs::uniform_real_distribution distribution(1.0, 3.0);
  for (const double number : {0x1.455d3deda1237p+0, 0x1.55c31f79e7e20p+1,
                              0x1.7807b7df20823p+1, 0x1.712b5fc3d3a60p+0}) {
    CHECK_EQ(distribution(random), number);
  }
  CHECK((distribution.min)() == 1 && (distribution.max)() == 3);
}
// The floats there are 2^24 and 2^24 + 2. From a half on the sum is rounded to
// the second one.
CONSTEXPR_TEST(random, real_numbers_are_never_the_upper_bound) {
  const unsigned long long numbers[] = {0, 0x7fffffff, 0xc0000000, 0xffffffff};
  listed<0xffffffff> words{numbers};
  hs::uniform_real_distribution<float> distribution(16777216, 16777218);
  for (int i = 0; i < 4; ++i) {
    CHECK_EQ(distribution(words), 16777216.0F);
  }
  words.next = numbers;
  const hs::uniform_real_distribution<float>::param_type below_0(-1, 0);
  CHECK_EQ(distribution(words, below_0), -1.0F);
  CHECK_EQ(distribution(words, below_0), -0.5F - 0x1p-24F);
  CHECK_EQ(distribution(words, below_0), -0.25F);
  CHECK_EQ(distribution(words, below_0), -0x1p-24F);
}
CONSTEXPR_TEST(random, one_real_number) {
  hs::minstd_rand random;
  hs::uniform_real_distribution<double> distribution(2, 2);
  CHECK_EQ(distribution(random), 2.0);
}
