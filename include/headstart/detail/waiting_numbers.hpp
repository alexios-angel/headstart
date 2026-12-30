#ifndef HEADSTART_DETAIL_WAITING_NUMBERS_HPP
#define HEADSTART_DETAIL_WAITING_NUMBERS_HPP

#include "random_sources.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The distributions of <random> for how long something takes, or how much
/// becomes of it.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

template <class T> class exponential_parameter : public one_parameter<T> {
public:
  constexpr explicit exponential_parameter(T lambda = 1)
      : one_parameter<T>(lambda) {
    HEADSTART_EXPECT(lambda > 0, "lambda isn't positive");
  }
  [[nodiscard]] constexpr T lambda() const { return this->number; }
};
template <class T> class gamma_parameters : public two_parameters<T, T> {
  using base = two_parameters<T, T>;

public:
  constexpr explicit gamma_parameters(T alpha = 1, T beta = 1)
      : base(alpha, beta) {
    HEADSTART_EXPECT(alpha > 0 && beta > 0, "alpha or beta isn't positive");
  }
  [[nodiscard]] constexpr T alpha() const { return this->first_number; }
  [[nodiscard]] constexpr T beta() const { return this->second_number; }
};
template <class T> class weibull_parameters : public two_parameters<T, T> {
  using base = two_parameters<T, T>;

public:
  constexpr explicit weibull_parameters(T a = 1, T b = 1) : base(a, b) {
    HEADSTART_EXPECT(a > 0 && b > 0, "a or b isn't positive");
  }
  [[nodiscard]] constexpr T a() const { return this->first_number; }
  [[nodiscard]] constexpr T b() const { return this->second_number; }
};
template <class T>
class extreme_value_parameters : public two_parameters<T, T> {
  using base = two_parameters<T, T>;

public:
  constexpr explicit extreme_value_parameters(T a = 0, T b = 1) : base(a, b) {
    HEADSTART_EXPECT(b > 0, "b isn't positive");
  }
  [[nodiscard]] constexpr T a() const { return this->first_number; }
  [[nodiscard]] constexpr T b() const { return this->second_number; }
};

} // namespace detail

/// How long it takes until something happens, if it happens lambda() times in a
/// unit of time on average.
template <class T = double>
class exponential_distribution
    : public detail::distribution<exponential_distribution<T>, T,
                                  detail::exponential_parameter<T>> {
  using base = typename exponential_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  exponential_distribution() = default;
  constexpr explicit exponential_distribution(T lambda)
      : base(param_type(lambda)) {}
  constexpr explicit exponential_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() { return 0; }
  [[nodiscard]] static constexpr T max() {
    return numeric_limits<T>::infinity();
  }

private:
  template <class Random>
  constexpr T pick(Random &random,
                   const detail::exponential_parameter<T> &shape) {
    return -detail::find_log(1 - detail::canonical<T>(random)) / shape.lambda();
  }
};

/// The sum of alpha() exponential numbers with a mean of beta(). alpha() can
/// have a fraction.
template <class T = double>
class gamma_distribution
    : public detail::distribution<gamma_distribution<T>, T,
                                  detail::gamma_parameters<T>,
                                  detail::gamma_source<T>> {
  using base = typename gamma_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  gamma_distribution() = default;
  constexpr explicit gamma_distribution(T alpha, T beta = 1)
      : base(param_type(alpha, beta)) {}
  constexpr explicit gamma_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() { return 0; }
  [[nodiscard]] static constexpr T max() {
    return numeric_limits<T>::infinity();
  }

private:
  template <class Random>
  constexpr T pick(Random &random, const detail::gamma_parameters<T> &shape) {
    return this->next_gamma(random, shape.alpha()) * shape.beta();
  }
};

/// How long something lasts, about b(). If a() is more than 1, it fails more
/// often the older it is, and if a() is less, the younger it is.
template <class T = double>
class weibull_distribution
    : public detail::distribution<weibull_distribution<T>, T,
                                  detail::weibull_parameters<T>> {
  using base = typename weibull_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  weibull_distribution() = default;
  constexpr explicit weibull_distribution(T a, T b = 1)
      : base(param_type(a, b)) {}
  constexpr explicit weibull_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() { return 0; }
  [[nodiscard]] static constexpr T max() {
    return numeric_limits<T>::infinity();
  }

private:
  template <class Random>
  constexpr T pick(Random &random, const detail::weibull_parameters<T> &shape) {
    const T number = -detail::find_log(1 - detail::canonical<T>(random));
    return shape.b() * detail::find_pow(number, 1 / shape.a());
  }
};

/// The largest one of many numbers, such as the highest water of a year. a() is
/// the most likely one, and b() says how far the others are away.
template <class T = double>
class extreme_value_distribution
    : public detail::distribution<extreme_value_distribution<T>, T,
                                  detail::extreme_value_parameters<T>> {
  using base = typename extreme_value_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  extreme_value_distribution() = default;
  constexpr explicit extreme_value_distribution(T a, T b = 1)
      : base(param_type(a, b)) {}
  constexpr explicit extreme_value_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() {
    return -numeric_limits<T>::infinity();
  }
  [[nodiscard]] static constexpr T max() {
    return numeric_limits<T>::infinity();
  }

private:
  template <class Random>
  constexpr T pick(Random &random,
                   const detail::extreme_value_parameters<T> &shape) {
    const T number =
        -detail::find_log(1 - detail::positive_canonical<T>(random));
    return shape.a() - detail::round_now(shape.b() * detail::find_log(number));
  }
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
