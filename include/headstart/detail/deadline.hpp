#ifndef HEADSTART_DETAIL_DEADLINE_HPP
#define HEADSTART_DETAIL_DEADLINE_HPP

#include "core.hpp"
#include "target.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// How long a thread waits at most, for locks and everything else that waits.
///
/// A duration is anything with a `period` and a `count()`, and a point in time
/// anything with a `clock`. So no lock has to read <chrono>, and those of std
/// fit, too.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

template <class T, class = void> inline constexpr bool is_moment = false;
template <class T>
inline constexpr bool
    is_moment<T, void_t<typename T::clock, typename T::duration>> = true;
/// A point in time has a `period`, too.
template <class T, class = void> inline constexpr bool is_duration = false;
template <class T>
inline constexpr bool
    is_duration<T, void_t<typename T::period, typename T::rep>> = !is_moment<T>;
template <class T>
using duration_only = enable_if_t<detail::is_duration<T>, int>;
template <class T> using moment_only = enable_if_t<detail::is_moment<T>, int>;

/// The largest number that divides both.
constexpr long long shared_divisor(long long a, long long b) noexcept {
  return b == 0 ? a : detail::shared_divisor(b, a % b);
}
/// The nanoseconds of a duration, rounded up. 0 is the least, and what is too
/// long for the number becomes the most.
template <class Duration>
constexpr long long nanoseconds_of(const Duration &duration) {
  using period = typename Duration::period;
  constexpr long long shared = detail::shared_divisor(1000000000, period::den);
  constexpr long long factor = 1000000000 / shared * period::num;
  constexpr long long divisor = period::den / shared;
  const double about = static_cast<double>(duration.count()) *
                       static_cast<double>(factor) /
                       static_cast<double>(divisor);
  if (!(about > 0)) {
    return 0;
  }
  if (about >= 9.2e18) {
    return 0x7fffffffffffffff;
  }
  const auto whole = static_cast<long long>(duration.count());
  if ((factor == 1 || divisor == 1) &&
      static_cast<typename Duration::rep>(whole) == duration.count()) {
    return (whole / divisor * factor) + (whole % divisor == 0 ? 0 : 1);
  }
  const auto rounded = static_cast<long long>(about);
  return rounded + (static_cast<double>(rounded) < about ? 1 : 0);
}

/// The moment at which a thread gives up.
class deadline {
public:
  template <class Duration>
  constexpr explicit deadline(const Duration &duration)
      : length_(detail::nanoseconds_of(duration)) {
    if (!is_constant_evaluated() && length_ > 0) {
      begin_ = system::time_now(true);
    }
  }
  /// How many nanoseconds that still are.
  [[nodiscard]] long long left() const noexcept {
    const long long gone = length_ > 0 ? system::time_now(true) - begin_ : 0;
    return gone < length_ ? length_ - gone : 0;
  }
  static constexpr bool comes() noexcept { return true; }

private:
  long long length_;
  long long begin_ = 0;
};

/// The same for a moment on a clock of its own. Somebody may set that clock
/// while a thread waits, so the moment may not be there yet at the end.
///
/// No time passes in a constant, so there every moment is over.
template <class Moment> constexpr deadline deadline_at(const Moment &when) {
  if (!is_constant_evaluated()) {
    const auto now = Moment::clock::now();
    // What is long over may be further away than a duration can say.
    if (now < when) {
      return deadline(when - now);
    }
  }
  return deadline(typename Moment::duration{});
}
template <class Moment> constexpr bool is_over(const Moment &when) {
  return is_constant_evaluated() || !(Moment::clock::now() < when);
}
/// Tries something with deadlines until it works or the moment is over.
template <class Moment, class Try>
constexpr bool try_until(const Moment &when, Try try_it) {
  while (!try_it(detail::deadline_at(when))) {
    if (detail::is_over(when)) {
      return false;
    }
  }
  return true;
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
