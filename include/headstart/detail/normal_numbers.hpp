#ifndef HEADSTART_DETAIL_NORMAL_NUMBERS_HPP
#define HEADSTART_DETAIL_NORMAL_NUMBERS_HPP

#include "../numbers.hpp"
#include "angle_functions.hpp"
#include "random_sources.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The normal distribution of <random>, and those that are made from it.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

template <class T> class normal_parameters : public two_parameters<T, T> {
  using base = two_parameters<T, T>;

public:
  constexpr explicit normal_parameters(T mean = 0, T stddev = 1)
      : base(mean, stddev) {
    HEADSTART_EXPECT(stddev > 0, "the standard deviation isn't positive");
  }
  [[nodiscard]] constexpr T mean() const { return this->first_number; }
  [[nodiscard]] constexpr T stddev() const { return this->second_number; }
};
template <class T> class lognormal_parameters : public two_parameters<T, T> {
  using base = two_parameters<T, T>;

public:
  constexpr explicit lognormal_parameters(T m = 0, T s = 1) : base(m, s) {
    HEADSTART_EXPECT(s > 0, "s isn't positive");
  }
  [[nodiscard]] constexpr T m() const { return this->first_number; }
  [[nodiscard]] constexpr T s() const { return this->second_number; }
};
template <class T> class cauchy_parameters : public two_parameters<T, T> {
  using base = two_parameters<T, T>;

public:
  constexpr explicit cauchy_parameters(T a = 0, T b = 1) : base(a, b) {
    HEADSTART_EXPECT(b > 0, "b isn't positive");
  }
  [[nodiscard]] constexpr T a() const { return this->first_number; }
  [[nodiscard]] constexpr T b() const { return this->second_number; }
};
template <class T> class fisher_f_parameters : public two_parameters<T, T> {
  using base = two_parameters<T, T>;

public:
  constexpr explicit fisher_f_parameters(T m = 1, T n = 1) : base(m, n) {
    HEADSTART_EXPECT(m > 0 && n > 0, "m or n isn't positive");
  }
  [[nodiscard]] constexpr T m() const { return this->first_number; }
  [[nodiscard]] constexpr T n() const { return this->second_number; }
};
/// The degrees of freedom, for two distributions.
template <class T> class freedom_parameter : public one_parameter<T> {
public:
  constexpr explicit freedom_parameter(T n = 1) : one_parameter<T>(n) {
    HEADSTART_EXPECT(n > 0, "n isn't positive");
  }
  [[nodiscard]] constexpr T n() const { return this->number; }
};

} // namespace detail

/// Numbers around mean(). Two thirds of them are at most stddev() away.
template <class T = double>
class normal_distribution
    : public detail::distribution<normal_distribution<T>, T,
                                  detail::normal_parameters<T>,
                                  detail::normal_source<T>> {
  using base = typename normal_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  normal_distribution() = default;
  constexpr explicit normal_distribution(T mean, T stddev = 1)
      : base(param_type(mean, stddev)) {}
  constexpr explicit normal_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() {
    return -numeric_limits<T>::infinity();
  }
  [[nodiscard]] static constexpr T max() {
    return numeric_limits<T>::infinity();
  }

private:
  template <class Random>
  constexpr T pick(Random &random, const detail::normal_parameters<T> &shape) {
    const T number = this->next_normal(random);
    return detail::round_now(number * shape.stddev()) + shape.mean();
  }
};

/// Numbers whose logarithms are normal, around m(), with a standard deviation
/// of s().
template <class T = double>
class lognormal_distribution
    : public detail::distribution<lognormal_distribution<T>, T,
                                  detail::lognormal_parameters<T>,
                                  detail::normal_source<T>> {
  using base = typename lognormal_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  lognormal_distribution() = default;
  constexpr explicit lognormal_distribution(T m, T s = 1)
      : base(param_type(m, s)) {}
  constexpr explicit lognormal_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() { return 0; }
  [[nodiscard]] static constexpr T max() {
    return numeric_limits<T>::infinity();
  }

private:
  template <class Random>
  constexpr T pick(Random &random,
                   const detail::lognormal_parameters<T> &shape) {
    const T number = this->next_normal(random);
    return detail::find_exp(detail::round_now(shape.s() * number) + shape.m());
  }
};

/// Sums of the squares of n() normal numbers.
template <class T = double>
class chi_squared_distribution
    : public detail::distribution<chi_squared_distribution<T>, T,
                                  detail::freedom_parameter<T>,
                                  detail::gamma_source<T>> {
  using base = typename chi_squared_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  chi_squared_distribution() = default;
  constexpr explicit chi_squared_distribution(T n) : base(param_type(n)) {}
  constexpr explicit chi_squared_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() { return 0; }
  [[nodiscard]] static constexpr T max() {
    return numeric_limits<T>::infinity();
  }

private:
  template <class Random>
  constexpr T pick(Random &random, const detail::freedom_parameter<T> &shape) {
    return 2 * this->next_gamma(random, shape.n() / 2);
  }
};

/// Quotients of two normal numbers, times b(), around a(). Very large ones are
/// so common that they have no mean.
template <class T = double>
class cauchy_distribution
    : public detail::distribution<cauchy_distribution<T>, T,
                                  detail::cauchy_parameters<T>> {
  using base = typename cauchy_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  cauchy_distribution() = default;
  constexpr explicit cauchy_distribution(T a, T b = 1)
      : base(param_type(a, b)) {}
  constexpr explicit cauchy_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() {
    return -numeric_limits<T>::infinity();
  }
  [[nodiscard]] static constexpr T max() {
    return numeric_limits<T>::infinity();
  }

private:
  /// The tangent of a random angle.
  template <class Random>
  constexpr T pick(Random &random, const detail::cauchy_parameters<T> &shape) {
    T share = detail::canonical<T>(random);
    while (share == T(0.5)) {
      share = detail::canonical<T>(random);
    }
    const T angle = detail::round_now(numbers::pi_v<T> * share);
    const T tangent = detail::find_sin(angle) / detail::find_cos(angle);
    return detail::round_now(shape.b() * tangent) + shape.a();
  }
};

/// Quotients of two chi-squared numbers, each divided by its own degrees of
/// freedom, m() and n().
template <class T = double>
class fisher_f_distribution
    : public detail::distribution<
          fisher_f_distribution<T>, T, detail::fisher_f_parameters<T>,
          detail::two_sources<detail::gamma_source<T>,
                              detail::gamma_source<T>>> {
  using base = typename fisher_f_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  fisher_f_distribution() = default;
  constexpr explicit fisher_f_distribution(T m, T n = 1)
      : base(param_type(m, n)) {}
  constexpr explicit fisher_f_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() { return 0; }
  [[nodiscard]] static constexpr T max() {
    return numeric_limits<T>::infinity();
  }

private:
  template <class Random>
  constexpr T pick(Random &random,
                   const detail::fisher_f_parameters<T> &shape) {
    const T above = this->first.next_gamma(random, shape.m() / 2);
    const T below = this->second.next_gamma(random, shape.n() / 2);
    return (above * shape.n()) / (below * shape.m());
  }
};

/// Student's t: what a mean of n() + 1 normal numbers is off, divided by what
/// these numbers say about their standard deviation.
template <class T = double>
class student_t_distribution
    : public detail::distribution<
          student_t_distribution<T>, T, detail::freedom_parameter<T>,
          detail::two_sources<detail::normal_source<T>,
                              detail::gamma_source<T>>> {
  using base = typename student_t_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  student_t_distribution() = default;
  constexpr explicit student_t_distribution(T n) : base(param_type(n)) {}
  constexpr explicit student_t_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() {
    return -numeric_limits<T>::infinity();
  }
  [[nodiscard]] static constexpr T max() {
    return numeric_limits<T>::infinity();
  }

private:
  template <class Random>
  constexpr T pick(Random &random, const detail::freedom_parameter<T> &shape) {
    const T above = this->first.next_normal(random);
    const T square = 2 * this->second.next_gamma(random, shape.n() / 2);
    return above * detail::find_sqrt(shape.n() / square);
  }
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
