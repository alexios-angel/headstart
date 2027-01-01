#include "check.hpp"

#include <headstart/random.hpp>
#include <headstart/type_traits.hpp>

#include <sstream>

namespace hs = headstart;

namespace {

/// A stream for a constant. It keeps numbers instead of their digits.
struct number_stream {
  enum : unsigned { none = 0, dec = 1, left = 2, skipws = 4, scientific = 8 };
  unsigned format = 0;
  int begin = 0;
  int end = 0;
  bool failed = false;
  double row[40]{};

  constexpr unsigned flags() const { return format; }
  constexpr unsigned flags(unsigned next) {
    const unsigned before = format;
    format = next;
    return before;
  }
  constexpr char fill() const { return ' '; }
  constexpr char fill(char) { return ' '; }
  constexpr char widen(char c) const { return c; }
  constexpr int precision() const { return 6; }
  constexpr int precision(int) { return 6; }
  constexpr bool fail() const { return failed; }
  static constexpr bool failbit = true;
  constexpr void setstate(bool fails) { failed = failed || fails; }

  friend constexpr void operator<<(number_stream &, char) {}
  template <class T, hs::enable_if_t<hs::is_arithmetic_v<T>, int> = 0>
  friend constexpr void operator<<(number_stream &to, const T &x) {
    to.row[to.end++] = static_cast<double>(x);
  }
  template <class T, hs::enable_if_t<hs::is_arithmetic_v<T>, int> = 0>
  friend constexpr void operator>>(number_stream &from, T &x) {
    if (from.begin == from.end) {
      from.failed = true;
    } else {
      x = static_cast<T>(from.row[from.begin++]);
    }
  }
};

/// Whether two distributions are the same, and go on in the same way.
template <class D> constexpr bool is_same(D a, D b) {
  hs::minstd_rand0 random;
  hs::minstd_rand0 other;
  for (int i = 0; i < 3; ++i) {
    if (!(a == b) || a != b || a(random) != b(other)) {
      return false;
    }
  }
  return a == b;
}
/// Whether a distribution keeps its parameters, and forgets the rest when it
/// has to. It must not have those of a new one.
template <class D> constexpr bool has_parameters(const D &distribution) {
  D one = distribution;
  D other;
  if (one == other || !(one != other) || one.param() == other.param()) {
    return false;
  }
  hs::minstd_rand random;
  hs::minstd_rand same;
  for (int i = 0; i < 3; ++i) {
    const auto number = one(random);
    if (number < (one.min)() || number > (one.max)() ||
        other(same, distribution.param()) != number) {
      return false;
    }
  }
  other.param(one.param());
  const bool is_equal = is_same(one, other);
  one.reset();
  other.reset();
  return is_equal && is_same(one, other) && is_same(one, distribution) &&
         is_same(D(distribution.param()), distribution);
}
/// The same for the text of a distribution that has made a number.
template <class D> constexpr bool comes_back(D distribution) {
  hs::minstd_rand random;
  distribution(random);
  number_stream stream;
  stream << distribution;
  D other;
  stream >> other;
  number_stream half;
  half << distribution;
  --half.end;
  D same;
  half >> same;
  return !stream.fail() && stream.begin == stream.end && half.fail() &&
         is_same(other, distribution) && is_same(same, D());
}

} // namespace

CONSTEXPR_TEST(random, parameters_of_uniform_distributions) {
  CHECK(has_parameters(hs::uniform_int_distribution(3, 9)));
  CHECK(has_parameters(hs::uniform_real_distribution(-3.0, 9.0)));
}
CONSTEXPR_TEST(random, parameters_of_normal_distributions) {
  CHECK(has_parameters(hs::normal_distribution(3.0, 2.0)));
  CHECK(has_parameters(hs::lognormal_distribution(3.0, 2.0)));
  CHECK(has_parameters(hs::cauchy_distribution(3.0, 2.0)));
}
CONSTEXPR_TEST(random, parameters_of_quotients) {
  CHECK(has_parameters(hs::chi_squared_distribution(3.0)));
  CHECK(has_parameters(hs::fisher_f_distribution(3.0, 2.0)));
}
CONSTEXPR_TEST(random, parameters_of_a_quotient_with_a_root) {
  CHECK(has_parameters(hs::student_t_distribution(3.0)));
}
CONSTEXPR_TEST(random, parameters_of_waiting_distributions) {
  CHECK(has_parameters(hs::exponential_distribution(3.0)));
  CHECK(has_parameters(hs::gamma_distribution(3.0, 2.0)));
  CHECK(has_parameters(hs::weibull_distribution(3.0, 2.0)));
  CHECK(has_parameters(hs::extreme_value_distribution(3.0, 2.0)));
}
CONSTEXPR_TEST(random, parameters_of_counting_distributions) {
  CHECK(has_parameters(hs::bernoulli_distribution(0.4)));
  CHECK(has_parameters(hs::binomial_distribution(10, 0.4)));
  CHECK(has_parameters(hs::geometric_distribution(0.4)));
  CHECK(has_parameters(hs::negative_binomial_distribution(10, 0.4)));
  CHECK(has_parameters(hs::poisson_distribution(4.0)));
}

CONSTEXPR_20_TEST(random, text_of_uniform_and_normal_distributions) {
  CHECK(comes_back(hs::uniform_int_distribution(3, 9)));
  CHECK(comes_back(hs::uniform_real_distribution(-3.0, 9.0)));
  CHECK(comes_back(hs::normal_distribution(3.0, 2.0)));
  CHECK(comes_back(hs::lognormal_distribution(3.0, 2.0)));
  CHECK(comes_back(hs::cauchy_distribution(3.0, 2.0)));
}
CONSTEXPR_20_TEST(random, text_of_quotients) {
  CHECK(comes_back(hs::chi_squared_distribution(3.0)));
  CHECK(comes_back(hs::fisher_f_distribution(3.0, 2.0)));
  CHECK(comes_back(hs::student_t_distribution(3.0)));
}
CONSTEXPR_20_TEST(random, text_of_waiting_distributions) {
  CHECK(comes_back(hs::exponential_distribution(3.0)));
  CHECK(comes_back(hs::gamma_distribution(3.0, 2.0)));
  CHECK(comes_back(hs::weibull_distribution(3.0, 2.0)));
  CHECK(comes_back(hs::extreme_value_distribution(3.0, 2.0)));
}
CONSTEXPR_20_TEST(random, text_of_counting_distributions) {
  CHECK(comes_back(hs::bernoulli_distribution(0.4)));
  CHECK(comes_back(hs::binomial_distribution(10, 0.4)));
  CHECK(comes_back(hs::geometric_distribution(0.4)));
  CHECK(comes_back(hs::negative_binomial_distribution(10, 0.4)));
  CHECK(comes_back(hs::poisson_distribution(4.0)));
}
// A std stream isn't constexpr.
TEST(random, text_with_all_digits) {
  hs::mt19937 random;
  hs::normal_distribution<float> distribution(0.1F, 0.3F);
  distribution(random);
  std::stringstream stream;
  stream.precision(3);
  stream << distribution;
  hs::normal_distribution<float> other;
  stream >> other;
  CHECK(other == distribution);
  CHECK_EQ(stream.precision(), 3);
}
