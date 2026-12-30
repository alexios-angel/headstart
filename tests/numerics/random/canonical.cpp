#include "check.hpp"
#include "listed.hpp"

#include <headstart/limits.hpp>
#include <headstart/random.hpp>

namespace hs = headstart;

namespace {

using listed_words = listed<0xffffffff>;

/// How many numbers there are isn't a power of 2, and more than 2^32.
using odd_engine =
    hs::linear_congruential_engine<unsigned long long, 16807, 0, 1099511627689>;

/// Whether the engine's first numbers become these.
template <class T, hs::size_t Bits, class Engine, hs::size_t Count>
constexpr bool becomes(Engine engine, const T (&numbers)[Count]) {
  for (const T number : numbers) {
    if (hs::generate_canonical<T, Bits>(engine) != number) {
      return false;
    }
  }
  return true;
}

} // namespace

// The numbers are from a program that isn't made of this library. It follows
// the words of the standard, with whole numbers of any size.
CONSTEXPR_TEST(random, canonical_from_32_bits) {
  CHECK((becomes<double, 53>(hs::mt19937(),
                             {0x1.1574f7b6848dcp-3, 0x1.ab863ef3cfc3fp-1,
                              0x1.f00f6fbe41046p-1, 0x1.c4ad7f0f4e980p-3,
                              0x1.3b9024ae87892p-2, 0x1.182d4c4a31f0dp-1})));
  CHECK((becomes<float, 24>(hs::mt19937(),
                            {0x1.a12376p-1F, 0x1.1574fp-3F, 0x1.cfc3f4p-1F,
                             0x1.ab863ep-1F, 0x1.0411a8p-3F, 0x1.f00f6ep-1F})));
}
CONSTEXPR_TEST(random, canonical_from_64_bits) {
  CHECK((becomes<double, 53>(hs::mt19937_64(),
                             {0x1.92da3239eded5p-1, 0x1.007deb1e2f202p-2,
                              0x1.6bdd196d57c8ap-1, 0x1.e4b1a45a9b722p-1,
                              0x1.3bbcad2d76180p-6, 0x1.9e9eaaf84345cp-2})));
  CHECK((becomes<float, 24>(hs::mt19937_64(),
                            {0x1.92da32p-1F, 0x1.007de8p-2F, 0x1.6bdd18p-1F,
                             0x1.e4b1a4p-1F, 0x1.3bbc8p-6F, 0x1.9e9ea8p-2F})));
}
CONSTEXPR_TEST(random, canonical_from_a_linear_engine) {
  CHECK((becomes<double, 53>(hs::minstd_rand(),
                             {0x1.5cf978d6fa800p-4, 0x1.c965f8e7b9a0bp-1,
                              0x1.853eb1822be4cp-3, 0x1.985bb0960b734p-2,
                              0x1.7d6c60232c16ap-1, 0x1.1f7b2b4984c71p-1})));
  CHECK((becomes<float, 24>(hs::minstd_rand(),
                            {0x1.7cp-16F, 0x1.5f09p-4F, 0x1.36511ep-1F,
                             0x1.cc1978p-1F, 0x1.f37eep-1F, 0x1.878b28p-3F})));
}
// Two of its numbers need more than 64 bits, so this is long division.
CONSTEXPR_TEST(random, canonical_from_an_odd_engine) {
  CHECK((becomes<double, 53>(odd_engine(),
                             {0x1.0d63af214f800p-12, 0x1.4971bd03699b4p-1,
                              0x1.79e6d50bbdbd6p-1, 0x1.d7fc1f673b66ep-1,
                              0x1.6de5a6df3a934p-3, 0x1.7ef7f0dd8a58ep-2})));
  CHECK((becomes<float, 24>(odd_engine(),
                            {0.0F, 0x1.0d6p-12F, 0x1.458424p-2F, 0x1.497306p-1F,
                             0x1.944d3cp-2F, 0x1.79e84ep-1F})));
}

// The first bits are the last ones of the number, or too many.
CONSTEXPR_TEST(random, bits_of_a_canonical_number) {
  const unsigned long long none[] = {0x7ff, 0};
  listed_words words{none};
  CHECK_EQ((hs::generate_canonical<double, 53>(words)), 0.0);
  const unsigned long long last[] = {0x800, 0};
  words.next = last;
  CHECK_EQ((hs::generate_canonical<double, 53>(words)), 0x1p-53);
  const unsigned long long second[] = {0, 1};
  words.next = second;
  CHECK_EQ((hs::generate_canonical<double, 53>(words)), 0x1p-32);
  const unsigned long long all[] = {0xffffffff, 0xffffffff};
  words.next = all;
  CHECK_EQ((hs::generate_canonical<double, 53>(words)), 1 - 0x1p-53);
  CHECK_EQ(words.next, all + 2);
}
CONSTEXPR_TEST(random, canonical_from_coins) {
  const unsigned long long sides[] = {1, 0, 0, 1, 1, 0, 1, 1};
  listed<1> coin{sides};
  CHECK_EQ((hs::generate_canonical<float, 3>(coin)), 0.125F);
  CHECK_EQ((hs::generate_canonical<double, 5>(coin)), 0x1.bp-1);
}

// Two numbers below 3 make one of 9 numbers. The first 8 of them are 4 results,
// each two times, and the last one is too much.
CONSTEXPR_TEST(random, canonical_leaves_out_what_is_too_much) {
  const unsigned long long numbers[] = {2, 2, 1, 2, 0, 0, 1, 0, 2, 0};
  listed<2> below_3{numbers};
  CHECK_EQ((hs::generate_canonical<double, 2>(below_3)), 0.75);
  CHECK_EQ(below_3.next, numbers + 4);
  CHECK_EQ((hs::generate_canonical<double, 2>(below_3)), 0.0);
  CHECK_EQ((hs::generate_canonical<double, 2>(below_3)), 0.0);
  CHECK_EQ((hs::generate_canonical<double, 2>(below_3)), 0.25);
}

CONSTEXPR_TEST(random, canonical_with_other_numbers_of_bits) {
  const unsigned long long numbers[] = {0xffffffff, 0x80000000};
  listed_words words{numbers};
  CHECK_EQ((hs::generate_canonical<double, 0>(words)), 0.0);
  CHECK_EQ(words.next, numbers);
  CHECK_EQ((hs::generate_canonical<double, 10>(words)), 1023.0 / 1024);
  CHECK_EQ(words.next, numbers + 1);
  // A float has only 24 bits.
  CHECK_EQ((hs::generate_canonical<float, 100>(words)), 0.5F);
}

namespace {

/// The first two numbers of an engine with 64 bits, as whole numbers.
template <class T, class Engine>
constexpr bool has_64_bits(Engine engine, unsigned long long first,
                           unsigned long long second) {
  if constexpr (hs::numeric_limits<T>::digits >= 64) {
    constexpr T count = T(0x1p32) * T(0x1p32);
    return hs::generate_canonical<T, 64>(engine) * count == T(first) &&
           hs::generate_canonical<T, 64>(engine) * count == T(second);
  }
  return true;
}
/// The first number with 113 bits, in two halves.
template <class T, class Engine>
constexpr bool has_113_bits(Engine engine, unsigned long long upper,
                            unsigned long long lower) {
  if constexpr (hs::numeric_limits<T>::digits == 113) {
    constexpr T count = T(0x1p32) * T(0x1p32);
    return hs::generate_canonical<T, 113>(engine) * T(0x1p113) ==
           (T(upper) * count) + T(lower);
  }
  return true;
}

} // namespace

CONSTEXPR_TEST(random, canonical_long_double) {
  CHECK(has_64_bits<long double>(hs::mt19937(), 0x22ae9ef6d091bb5c,
                                 0xd5c31f79e7e1faee));
  CHECK(has_64_bits<long double>(hs::mt19937_64(), 0xc96d191cf6f6aea6,
                                 0x401f7ac78bc80f1c));
  CHECK(has_64_bits<long double>(hs::minstd_rand(), 0x99f23e8efb1b542c,
                                 0x308f82477413f616));
  CHECK(has_64_bits<long double>(odd_engine(), 0x10d64bc645fca1,
                                 0xa4b98326a0d8751a));
  CHECK(has_113_bits<long double>(hs::mt19937(), 0x1ab863ef3cfc3,
                                  0xf5dc455d3deda123));
  CHECK(has_113_bits<long double>(hs::mt19937_64(), 0x803ef58f1790,
                                  0x1e3992da3239eded));
  CHECK(has_113_bits<long double>(hs::minstd_rand(), 0x1c8ba5d28a6ce,
                                  0x8cfca7afbf7992f2));
  CHECK(has_113_bits<long double>(odd_engine(), 0xa409824f52c0,
                                  0xa675cbf3363fd8b0));
}
