#ifndef HEADSTART_SEMAPHORE_HPP
#define HEADSTART_SEMAPHORE_HPP

#include "detail/atomic_wait.hpp"
#include "detail/deadline.hpp"
#include "detail/raise.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A number of things that threads take and give back. Who wants one when there
/// is none waits.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {
/// It isn't constexpr, so a compiler shows its name.
inline void nobody_can_release_the_semaphore_that_this_constant_waits_for() {}
} // namespace detail

/// Threads can take one of a number of things, and any thread can add some.
/// There are never more than `Most`.
template <ptrdiff_t Most = 0x7fffffff> class counting_semaphore {
  static_assert(Most >= 0, "headstart::counting_semaphore<Most>: Most isn't "
                           "negative");
  using number = conditional_t<(Most > 0x7fffffff), ptrdiff_t, int>;

public:
  [[nodiscard]] static constexpr ptrdiff_t max() noexcept { return Most; }

  constexpr explicit counting_semaphore(ptrdiff_t desired) noexcept
      : count_(static_cast<number>(desired)) {
    HEADSTART_EXPECT(desired >= 0 && desired <= Most,
                     "counting_semaphore: a number from 0 to max()");
  }
  counting_semaphore(const counting_semaphore &) = delete;
  counting_semaphore &operator=(const counting_semaphore &) = delete;

  /// Adds some, and wakes threads that wait for them. As soon as they are there
  /// another thread may end the life of this object.
  constexpr void release(ptrdiff_t update = 1) noexcept {
    [[maybe_unused]] const number old =
        detail::atoms::fetch<detail::atoms::change::plus>(
            count_, static_cast<number>(update), memory_order::release);
    HEADSTART_EXPECT(update >= 0 && update <= Most - old,
                     "counting_semaphore::release: more than max()");
    if (update > 0) {
      detail::atoms::notify(count_, update > 1);
    }
  }

  /// Takes one, and waits if there is none.
  constexpr void acquire() noexcept { take(detail::atoms::no_end{}); }
  [[nodiscard]] constexpr bool try_acquire() noexcept {
    number now = detail::atoms::load(count_, memory_order::relaxed);
    while (now > 0) {
      if (detail::atoms::compare_exchange(
              count_, now, static_cast<number>(now - 1),
              {memory_order::acquire, memory_order::relaxed, true})) {
        return true;
      }
    }
    return false;
  }
  /// Says false if there is none before the time is over.
  template <class Duration, detail::duration_only<Duration> = 0>
  [[nodiscard]] constexpr bool try_acquire_for(const Duration &longest) {
    return take(detail::deadline(longest));
  }
  template <class Moment, detail::moment_only<Moment> = 0>
  [[nodiscard]] constexpr bool try_acquire_until(const Moment &when) {
    return detail::try_until(
        when, [&](const detail::deadline &end) { return take(end); });
  }

private:
  template <class End> constexpr bool take(const End &end) noexcept {
    while (!try_acquire()) {
      if (!wait_for_one(end)) {
        return false;
      }
    }
    return true;
  }
  /// Says false if there is still none at the end.
  template <class End> constexpr bool wait_for_one(const End &end) noexcept {
    if (!is_constant_evaluated()) {
      return detail::atoms::real_wait(count_, number{0}, memory_order::relaxed,
                                      end);
    }
    if (is_same_v<End, detail::atoms::no_end>) {
      detail::nobody_can_release_the_semaphore_that_this_constant_waits_for();
    }
    return false;
  }

  number count_;
};

/// One thing, or none.
using binary_semaphore = counting_semaphore<1>;

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
