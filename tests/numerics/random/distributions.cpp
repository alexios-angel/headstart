#include "check.hpp"
#include "listed.hpp"

#include <headstart/random.hpp>

namespace hs = headstart;

namespace {

/// Whether mt19937's first numbers become these.
template <class D, hs::size_t Count>
constexpr bool becomes(D distribution,
                       const typename D::result_type (&numbers)[Count]) {
  hs::mt19937 random;
  for (const auto number : numbers) {
    if (!is_promised(distribution(random), number)) {
      return false;
    }
  }
  return true;
}

} // namespace

// All numbers here are a promise: no version of the library may give others.
// They are from a program that isn't made of this library. It has the same
// formulas, and functions that are calculated with 60 digits.
CONSTEXPR_TEST(random, normal_numbers) {
  CHECK(becomes(hs::normal_distribution(5.0, 2.0),
                {0x1.51384491bd877p+2, 0x1.2d435c9e87ab6p+2,
                 0x1.7af695ce1da82p+2, 0x1.41d9ea6913f18p+0,
                 0x1.54f48124e135dp+2, 0x1.249358504aee1p+2}));
}
CONSTEXPR_TEST(random, lognormal_numbers) {
  CHECK(becomes(hs::lognormal_distribution(1.0, 0.5),
                {0x1.742637ec3753ep+1, 0x1.4362368c5c4ffp+1,
                 0x1.b60f4ce1b4f33p+1, 0x1.1100f16dc6466p+0,
                 0x1.799e7f9341bfap+1, 0x1.3897ee7f4c0ebp+1}));
}
CONSTEXPR_TEST(random, exponential_numbers) {
  CHECK(becomes(hs::exponential_distribution(1.5),
                {0x1.8d85f5e2d2569p-4, 0x1.33848bd47a6b3p+0,
                 0x1.2810a3b983dc3p+1, 0x1.550b3612be126p-3,
                 0x1.f700e455e5dc5p-3, 0x1.0e749ed3ecd1dp-1}));
}
CONSTEXPR_TEST(random, gamma_numbers) {
  CHECK(becomes(hs::gamma_distribution(2.5, 2.0),
                {0x1.2f75d0f7ec39ep+2, 0x1.f550aae0d9f19p+1,
                 0x1.757e546d62887p+2, 0x1.35560823ef3c9p+2,
                 0x1.ddc8ffc4b68c1p+1, 0x1.517b5744831f5p+2}));
}
CONSTEXPR_TEST(random, gamma_numbers_for_less_than_1) {
  CHECK(becomes(hs::gamma_distribution(0.5, 3.0),
                {0x1.8ba751d0c3607p-3, 0x1.d320880ccde40p-1,
                 0x1.856edad67e3b2p-14, 0x1.2ab081303b842p+0,
                 0x1.d84525296d13ap-2, 0x1.e49b8053e22bep+1}));
}
CONSTEXPR_TEST(random, weibull_numbers) {
  CHECK(becomes(hs::weibull_distribution(1.5, 2.0),
                {0x1.1b602b3ee3760p-1, 0x1.7b1243f8c512ep+1,
                 0x1.255a14b73396ap+2, 0x1.9625138605ea2p-1,
                 0x1.071f63130ef97p+0, 0x1.b669360bf44d2p+0}));
}
CONSTEXPR_TEST(random, extreme_value_numbers) {
  CHECK(becomes(hs::extreme_value_distribution(1.0, 2.0),
                {0x1.36a97e834b4bfp+2, -0x1.6bcf0ba741b50p-3,
                 -0x1.7cef629330c7ap+0, 0x1.e31bcd6bab2f8p+1,
                 0x1.7fa16aced4b30p+1, 0x1.772b3d33d81eep+0}));
}
CONSTEXPR_TEST(random, cauchy_numbers) {
  CHECK(becomes(hs::cauchy_distribution(1.0, 2.0),
                {0x1.e819e638b0d31p+0, -0x1.202bb020b7728p-3,
                 0x1.9b86ff4a1dcf1p-1, 0x1.552fa8fb58bf2p+1,
                 0x1.f410d6bbf4aacp+1, -0x1.8c3fbbff7f09bp+3}));
}
CONSTEXPR_TEST(random, chi_squared_numbers) {
  CHECK(becomes(hs::chi_squared_distribution(3.0),
                {0x1.516e72646a170p+1, 0x1.03fdc9f33c590p+1,
                 0x1.bd01e8c39fd13p+1, 0x1.5a42ab414b43dp+1,
                 0x1.e68208418e671p+0, 0x1.8512db89cca39p+1}));
}
CONSTEXPR_TEST(random, fisher_f_numbers) {
  CHECK(becomes(hs::fisher_f_distribution(4.0, 6.0),
                {0x1.a892b039dc3f1p+0, 0x1.b1b9fb9613124p+0,
                 0x1.4cf3b0f3d39e9p-1, 0x1.4e810a00ee613p-1,
                 0x1.ae1a6b83707b2p+0, 0x1.31245b2b16ac9p-3}));
}
CONSTEXPR_TEST(random, student_t_numbers) {
  CHECK(becomes(hs::student_t_distribution(5.0),
                {0x1.fe0c69e461c3fp-4, -0x1.30e9dcf6bef9ap-3,
                 0x1.0188ecb4dc754p+0, 0x1.ae8d0b90d7fb2p-2,
                 -0x1.60d47895c8326p-1, 0x1.9cace73877467p+2}));
}

CONSTEXPR_TEST(random, bernoulli_numbers) {
  CHECK(becomes(hs::bernoulli_distribution(0.3),
                {true, false, false, true, false, false}));
}
CONSTEXPR_TEST(random, binomial_numbers) {
  CHECK(becomes(hs::binomial_distribution(20, 0.3), {4, 8, 10, 4, 5, 6}));
  CHECK(becomes(hs::binomial_distribution(100, 0.4), {34, 54, 37, 33, 37, 33}));
}
CONSTEXPR_TEST(random, binomial_numbers_that_count_what_fails) {
  CHECK(becomes(hs::binomial_distribution(1000, 0.7),
                {718, 657, 708, 721, 709, 721}));
}
CONSTEXPR_TEST(random, geometric_numbers) {
  CHECK(becomes(hs::geometric_distribution(0.1), {1, 17, 32, 2, 3, 7}));
}
CONSTEXPR_TEST(random, negative_binomial_numbers) {
  CHECK(becomes(hs::negative_binomial_distribution(5, 0.3),
                {8, 8, 12, 5, 7, 16}));
}
CONSTEXPR_TEST(random, poisson_numbers) {
  CHECK(becomes(hs::poisson_distribution(4.0), {2, 6, 8, 2, 3, 4}));
  CHECK(becomes(hs::poisson_distribution(100.0), {87, 130, 94, 85, 94, 86}));
}
// The standard forbids NaN. But then these end, too. They only run, because GCC
// 10 compares no NaN in a constant, and no compiler adds to one there.
TEST(random, no_events_without_a_mean) {
  hs::minstd_rand random;
  hs::poisson_distribution events(hs::numeric_limits<double>::quiet_NaN());
  CHECK_EQ(events(random), 0);
}
TEST(random, no_successes_without_a_chance) {
  constexpr double nan = hs::numeric_limits<double>::quiet_NaN();
  hs::minstd_rand random;
  hs::binomial_distribution successes(100, nan);
  const int number = successes(random);
  CHECK(0 <= number && number <= 100);
  hs::negative_binomial_distribution failures(5, nan);
  CHECK_EQ(failures(random), 0);
}
// Their spread is only a small part of them, and all digits matter. The type is
// that of the numbers here, as clang turns no `long` in a list into another
// one.
CONSTEXPR_TEST(random, very_large_counts) {
  using large = decltype(999999960145891);
  CHECK(becomes(hs::poisson_distribution<large>(1e15),
                {999999960145891, 999999982179056, 999999954677647,
                 999999981046271, 999999955304359, 1000000042644294}));
  CHECK(becomes(hs::binomial_distribution<large>(1000000000000000, 0.3),
                {299999981742472, 299999991834787, 299999979238501,
                 299999991315813, 299999979525464, 300000019535223}));
}
