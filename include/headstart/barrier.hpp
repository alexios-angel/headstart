#ifndef HEADSTART_BARRIER_HPP
#define HEADSTART_BARRIER_HPP

#include "detail/atomic_wait.hpp"
#include "detail/raise.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A place where threads wait for each other, again and again.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {
/// It isn't constexpr, so a compiler shows its name.
inline void nobody_else_can_arrive_at_the_barrier_of_this_constant() {}

struct nothing_to_complete {
  constexpr void operator()() const noexcept {}
};
} // namespace detail

/// A number of threads work in phases. Nobody starts the next one before all
/// have arrived at the end of this one. The last thread to arrive calls the
/// function in between.
///
// ponytail: all threads count at one place. A tree of places would be better
// for hundreds of threads.
template <class Completion = detail::nothing_to_complete> class barrier {
public:
  [[nodiscard]] static constexpr ptrdiff_t max() noexcept { return 0x7fffffff; }

  constexpr explicit barrier(ptrdiff_t expected,
                             Completion completion = Completion())
      : expected_(static_cast<int>(expected)), missing_(expected_),
        completion_(static_cast<Completion &&>(completion)) {
    HEADSTART_EXPECT(expected >= 0 && expected <= max(),
                     "barrier: a number from 0 to max()");
  }
  barrier(const barrier &) = delete;
  barrier &operator=(const barrier &) = delete;

  /// The phase in which a thread has arrived.
  class arrival_token {
    friend barrier;
    constexpr explicit arrival_token(int phase) noexcept : phase_(phase) {}
    int phase_;
  };

  /// Says that so many have arrived, without waiting for the others. The last
  /// one of a phase completes it.
  [[nodiscard]] constexpr arrival_token arrive(ptrdiff_t update = 1) {
    // This phase can't end without these, so it is the right one.
    const int phase = detail::atoms::load(phase_, memory_order::relaxed);
    const int old = detail::atoms::fetch<detail::atoms::change::minus>(
        missing_, static_cast<int>(update), memory_order::acq_rel);
    HEADSTART_EXPECT(update > 0 && update <= old,
                     "barrier::arrive: more than are missing");
    if (old == update) {
      complete();
    }
    return arrival_token(phase);
  }
  /// Waits for the end of that phase, if it isn't over yet.
  constexpr void wait(arrival_token &&arrival) const noexcept {
    const int phase = detail::atoms::load(phase_, memory_order::acquire);
    if (phase != arrival.phase_) {
      return;
    }
    if (is_constant_evaluated()) {
      detail::nobody_else_can_arrive_at_the_barrier_of_this_constant();
    } else {
      detail::atoms::real_wait(phase_, phase, memory_order::acquire);
    }
  }
  /// Waits until all have arrived.
  constexpr void arrive_and_wait() { wait(arrive()); }
  /// This thread has arrived for the last time. The next phases don't wait for
  /// it any more.
  constexpr void arrive_and_drop() {
    detail::atoms::fetch<detail::atoms::change::minus>(expected_, 1,
                                                       memory_order::relaxed);
    static_cast<void>(arrive());
  }

private:
  constexpr void complete() {
    completion_();
    detail::atoms::store(missing_,
                         detail::atoms::load(expected_, memory_order::relaxed),
                         memory_order::relaxed);
    detail::atoms::fetch<detail::atoms::change::plus>(phase_, 1,
                                                      memory_order::release);
    detail::atoms::notify(phase_, true);
  }

  int expected_;
  int missing_;
  int phase_ = 0;
  HEADSTART_NO_UNIQUE_ADDRESS Completion completion_;
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
