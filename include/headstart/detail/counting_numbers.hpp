#ifndef HEADSTART_DETAIL_COUNTING_NUMBERS_HPP
#define HEADSTART_DETAIL_COUNTING_NUMBERS_HPP

#include "random_counts.hpp"
#include "random_sources.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The distributions of <random> for how often something happens.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

class bernoulli_parameter : public one_parameter<double> {
public:
  constexpr explicit bernoulli_parameter(double p = 0.5) : one_parameter(p) {
    HEADSTART_EXPECT(p >= 0 && p <= 1, "p isn't from 0 to 1");
  }
  [[nodiscard]] constexpr double p() const { return this->number; }
};
class geometric_parameter : public one_parameter<double> {
public:
  constexpr explicit geometric_parameter(double p = 0.5) : one_parameter(p) {
    HEADSTART_EXPECT(p > 0 && p < 1, "p isn't between 0 and 1");
  }
  [[nodiscard]] constexpr double p() const { return this->number; }
};
class poisson_parameter : public one_parameter<double> {
public:
  constexpr explicit poisson_parameter(double mean = 1) : one_parameter(mean) {
    HEADSTART_EXPECT(mean > 0, "the mean isn't positive");
  }
  [[nodiscard]] constexpr double mean() const { return this->number; }
};
template <class T>
class binomial_parameters : public two_parameters<T, double> {
  using base = two_parameters<T, double>;

public:
  constexpr explicit binomial_parameters(T t = 1, double p = 0.5) : base(t, p) {
    HEADSTART_EXPECT(t >= 0 && p >= 0 && p <= 1,
                     "t is negative, or p isn't from 0 to 1");
  }
  [[nodiscard]] constexpr T t() const { return this->first_number; }
  [[nodiscard]] constexpr double p() const { return this->second_number; }
};
template <class T>
class negative_binomial_parameters : public two_parameters<T, double> {
  using base = two_parameters<T, double>;

public:
  constexpr explicit negative_binomial_parameters(T k = 1, double p = 0.5)
      : base(k, p) {
    HEADSTART_EXPECT(k > 0 && p > 0 && p <= 1,
                     "k isn't positive, or p isn't more than 0 and up to 1");
  }
  [[nodiscard]] constexpr T k() const { return this->first_number; }
  [[nodiscard]] constexpr double p() const { return this->second_number; }
};

} // namespace detail

/// True as often as p() says, which is from 0 to 1.
class bernoulli_distribution
    : public detail::distribution<bernoulli_distribution, bool,
                                  detail::bernoulli_parameter> {
  using base = bernoulli_distribution::distribution;
  friend base;

public:
  using base::param_type;

  bernoulli_distribution() = default;
  constexpr explicit bernoulli_distribution(double p) : base(param_type(p)) {}
  constexpr explicit bernoulli_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr bool min() { return false; }
  [[nodiscard]] static constexpr bool max() { return true; }

private:
  template <class Random>
  constexpr bool pick(Random &random,
                      const detail::bernoulli_parameter &shape) {
    return detail::canonical<double>(random) < shape.p();
  }
};

/// How many of t() tries succeed, if each of them does with a chance of p().
template <class T = int>
class binomial_distribution
    : public detail::distribution<binomial_distribution<T>, T,
                                  detail::binomial_parameters<T>> {
  using base = typename binomial_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  binomial_distribution() = default;
  constexpr explicit binomial_distribution(T t, double p = 0.5)
      : base(param_type(t, p)) {}
  constexpr explicit binomial_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() { return 0; }
  [[nodiscard]] constexpr T max() const { return this->t(); }

private:
  /// If most of them succeed, it counts those that fail.
  template <class Random>
  constexpr T pick(Random &random,
                   const detail::binomial_parameters<T> &shape) {
    const bool is_rare = shape.p() <= 0.5;
    const double chance = is_rare ? shape.p() : 1 - shape.p();
    const T count = detail::to_whole<T>(detail::count_successes(
        random, static_cast<double>(shape.t()), chance));
    const T number = count < shape.t() ? count : shape.t();
    return is_rare ? number : static_cast<T>(shape.t() - number);
  }
};

/// How many tries fail before the first one that succeeds, if each of them does
/// with a chance of p().
template <class T = int>
class geometric_distribution
    : public detail::distribution<geometric_distribution<T>, T,
                                  detail::geometric_parameter> {
  using base = typename geometric_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  geometric_distribution() = default;
  constexpr explicit geometric_distribution(double p) : base(param_type(p)) {}
  constexpr explicit geometric_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() { return 0; }
  [[nodiscard]] static constexpr T max() { return (numeric_limits<T>::max)(); }

private:
  template <class Random>
  constexpr T pick(Random &random, const detail::geometric_parameter &shape) {
    return detail::to_whole<T>(
        detail::find_log(1 - detail::canonical<double>(random)) /
        detail::log_of_rest(shape.p()));
  }
};

/// How many tries fail before k() of them succeed, if each of them does with a
/// chance of p().
template <class T = int>
class negative_binomial_distribution
    : public detail::distribution<negative_binomial_distribution<T>, T,
                                  detail::negative_binomial_parameters<T>,
                                  detail::gamma_source<double>> {
  using base = typename negative_binomial_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  negative_binomial_distribution() = default;
  constexpr explicit negative_binomial_distribution(T k, double p = 0.5)
      : base(param_type(k, p)) {}
  constexpr explicit negative_binomial_distribution(
      const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() { return 0; }
  [[nodiscard]] static constexpr T max() { return (numeric_limits<T>::max)(); }

private:
  /// Those that fail are events of Poisson with a mean that is random, too.
  template <class Random>
  constexpr T pick(Random &random,
                   const detail::negative_binomial_parameters<T> &shape) {
    const double wait =
        this->next_gamma(random, static_cast<double>(shape.k()));
    const double mean = detail::round_now(wait * ((1 - shape.p()) / shape.p()));
    return detail::to_whole<T>(detail::count_events(random, mean));
  }
};

/// How often something happens in some time, if it happens mean() times on
/// average.
template <class T = int>
class poisson_distribution
    : public detail::distribution<poisson_distribution<T>, T,
                                  detail::poisson_parameter> {
  using base = typename poisson_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  poisson_distribution() = default;
  constexpr explicit poisson_distribution(double mean)
      : base(param_type(mean)) {}
  constexpr explicit poisson_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() { return 0; }
  [[nodiscard]] static constexpr T max() { return (numeric_limits<T>::max)(); }

private:
  template <class Random>
  constexpr T pick(Random &random, const detail::poisson_parameter &shape) {
    return detail::to_whole<T>(detail::count_events(random, shape.mean()));
  }
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
