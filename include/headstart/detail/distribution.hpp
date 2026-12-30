#ifndef HEADSTART_DETAIL_DISTRIBUTION_HPP
#define HEADSTART_DETAIL_DISTRIBUTION_HPP

#include "../limits.hpp"
#include "raise.hpp"
#include "stream_text.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What the distributions of <random> have in common.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

#if HEADSTART_GCC && HEADSTART_GCC < 12 && defined(__FP_FAST_FMA)
template <class T> HEADSTART_ALWAYS_INLINE T read_from_memory(T x) noexcept {
  const volatile T kept = x;
  return kept;
}
#endif
/// x, a product that something is added to, here or in a function that gets it.
/// Some processors can multiply and add in one step, which rounds once instead
/// of twice, and then a distribution would give other numbers there. This keeps
/// the two steps apart.
template <class T> HEADSTART_ALWAYS_INLINE constexpr T round_now(T x) noexcept {
#if HEADSTART_GCC && defined(__FP_FAST_FMA)
  if (!__builtin_is_constant_evaluated()) {
#if HEADSTART_GCC >= 12
    return __builtin_assoc_barrier(x);
#else
    return detail::read_from_memory(x);
#endif
  }
#endif
  return x;
}

/// The one number that shapes a distribution. A class made from this one gives
/// it a name, such as mean().
template <class A> class one_parameter {
public:
  friend constexpr bool operator==(const one_parameter &a,
                                   const one_parameter &b) {
    return a.number == b.number;
  }
  friend constexpr bool operator!=(const one_parameter &a,
                                   const one_parameter &b) {
    return !(a == b);
  }

protected:
  constexpr explicit one_parameter(A value) : number(value) {}
  template <class Function> constexpr void show_parameters(Function &show) {
    show(number);
  }
  A number;
};
/// The same for two numbers.
template <class A, class B> class two_parameters {
public:
  friend constexpr bool operator==(const two_parameters &a,
                                   const two_parameters &b) {
    return a.first_number == b.first_number &&
           a.second_number == b.second_number;
  }
  friend constexpr bool operator!=(const two_parameters &a,
                                   const two_parameters &b) {
    return !(a == b);
  }

protected:
  constexpr two_parameters(A first, B second)
      : first_number(first), second_number(second) {}
  template <class Function> constexpr void show_parameters(Function &show) {
    show(first_number);
    show(second_number);
  }
  A first_number;
  B second_number;
};

/// The source of a distribution that needs only the generator.
struct no_source {
  template <class Function>
  constexpr void show_source(Function & /*show*/) const {}
  friend constexpr bool operator==(const no_source & /*a*/,
                                   const no_source & /*b*/) {
    return true;
  }
};

/// All that a distribution has but pick(), which makes a number from a
/// generator and `Parameters`. The functions of these are also in the
/// distribution and in its param_type. `Source` gives numbers of another
/// distribution, and may keep one of them for the next time.
template <class Derived, class Result, class Parameters,
          class Source = no_source>
class distribution
    : public Parameters,
      public has_text<Derived,
                      distribution<Derived, Result, Parameters, Source>>,
      protected Source {
  friend Derived;
  friend has_text<Derived, distribution>;
  distribution() = default;
  constexpr explicit distribution(const Parameters &parameters)
      : Parameters(parameters) {}

public:
  using result_type = Result;
  class param_type : public Parameters {
  public:
    using distribution_type = Derived;
    using Parameters::Parameters;
    param_type() = default;
    constexpr explicit param_type(const Parameters &parameters)
        : Parameters(parameters) {}
  };

  [[nodiscard]] constexpr param_type param() const {
    return param_type(static_cast<const Parameters &>(*this));
  }
  constexpr void param(const param_type &parameters) {
    static_cast<Parameters &>(*this) = parameters;
  }
  /// From here on the numbers depend only on the generator, and not on the last
  /// one.
  constexpr void reset() { static_cast<Source &>(*this) = Source(); }

  template <class Random> constexpr Result operator()(Random &random) {
    return static_cast<Derived &>(*this).pick(random, *this);
  }
  template <class Random>
  constexpr Result operator()(Random &random, const param_type &parameters) {
    return static_cast<Derived &>(*this).pick(random, parameters);
  }

  friend constexpr bool operator==(const Derived &a, const Derived &b) {
    const distribution &x = a;
    const distribution &y = b;
    return static_cast<const Parameters &>(x) ==
               static_cast<const Parameters &>(y) &&
           static_cast<const Source &>(x) == static_cast<const Source &>(y);
  }
  friend constexpr bool operator!=(const Derived &a, const Derived &b) {
    return !(a == b);
  }

private:
  template <class Function> constexpr void show_state(Function show) {
    this->show_parameters(show);
    this->show_source(show);
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
