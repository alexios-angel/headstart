#ifndef HEADSTART_LATCH_HPP
#define HEADSTART_LATCH_HPP

#include "detail/atomic_wait.hpp"
#include "detail/raise.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A door that opens once, when enough has been counted, and stays open.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {
/// It isn't constexpr, so a compiler shows its name.
inline void nobody_can_count_down_the_latch_that_this_constant_waits_for() {}
} // namespace detail

/// Threads wait here until a number of steps have been made, by whomever.
class latch {
public:
  [[nodiscard]] static constexpr ptrdiff_t max() noexcept { return 0x7fffffff; }

  constexpr explicit latch(ptrdiff_t expected) noexcept
      : missing_(static_cast<int>(expected)) {
    HEADSTART_EXPECT(expected >= 0 && expected <= max(),
                     "latch: a number from 0 to max()");
  }
  latch(const latch &) = delete;
  latch &operator=(const latch &) = delete;

  /// Counts some steps. After the last one the threads go on, and one of them
  /// may end the life of this object.
  constexpr void count_down(ptrdiff_t update = 1) noexcept {
    const int old = detail::atoms::fetch<detail::atoms::change::minus>(
        missing_, static_cast<int>(update), memory_order::release);
    HEADSTART_EXPECT(update >= 0 && update <= old,
                     "latch::count_down: more than are missing");
    if (old == update) {
      detail::atoms::notify(missing_, true);
    }
  }
  /// Whether all steps have been made.
  [[nodiscard]] constexpr bool try_wait() const noexcept {
    return detail::atoms::load(missing_, memory_order::acquire) == 0;
  }
  constexpr void wait() const noexcept {
    int now = detail::atoms::load(missing_, memory_order::acquire);
    if (is_constant_evaluated() && now != 0) {
      detail::nobody_can_count_down_the_latch_that_this_constant_waits_for();
    }
    while (now != 0) {
      detail::atoms::real_wait(missing_, now, memory_order::relaxed);
      now = detail::atoms::load(missing_, memory_order::acquire);
    }
  }
  constexpr void arrive_and_wait(ptrdiff_t update = 1) noexcept {
    count_down(update);
    wait();
  }

private:
  int missing_;
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
