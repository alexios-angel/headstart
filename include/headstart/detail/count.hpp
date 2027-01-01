#ifndef HEADSTART_DETAIL_COUNT_HPP
#define HEADSTART_DETAIL_COUNT_HPP

#include "core.hpp"

// Others have the builtins that it makes, and needn't even read it.
#if HEADSTART_MSVC
#include "../arch/msvc.hpp"
#endif

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Counts of users, which several threads may change at once.

#if defined(__linux__) && __has_include(<sys/single_threaded.h>)
// Since version 2.32 glibc says here whether the program has only one thread. A
// program without glibc doesn't have it, so it is weak.
#define HEADSTART_KNOWS_THREADS 1
// NOLINTNEXTLINE(bugprone-reserved-identifier,readability-identifier-naming)
extern "C" char __libc_single_threaded __attribute__((__weak__));
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Whether a count can be changed as any other number. That is several times
/// as fast.
constexpr bool is_alone() noexcept {
#ifdef HEADSTART_KNOWS_THREADS
  if (!__builtin_is_constant_evaluated()) {
    return &__libc_single_threaded != nullptr && __libc_single_threaded != 0;
  }
#endif
  return __builtin_is_constant_evaluated();
}
#undef HEADSTART_KNOWS_THREADS

/// One user more.
constexpr void count_up(int &users) noexcept {
  if (__builtin_is_constant_evaluated() || detail::is_alone()) {
    ++users;
    return;
  }
  __atomic_fetch_add(&users, 1, __ATOMIC_RELAXED);
}
/// One user less. Gives the number that is left.
constexpr int count_down(int &users) noexcept {
  if (__builtin_is_constant_evaluated() || detail::is_alone()) {
    return --users;
  }
  return __atomic_sub_fetch(&users, 1, __ATOMIC_ACQ_REL);
}
/// How many there are now. Another thread may change it at once.
constexpr int count_of(const int &users) noexcept {
  if (__builtin_is_constant_evaluated()) {
    return users;
  }
  return __atomic_load_n(&users, __ATOMIC_RELAXED);
}
/// Whether there is one user. Then everything that the others did is over.
constexpr bool is_only_one(const int &users) noexcept {
  if (__builtin_is_constant_evaluated()) {
    return users == 1;
  }
  return __atomic_load_n(&users, __ATOMIC_ACQUIRE) == 1;
}
/// One user more, but only if there is one already.
constexpr bool count_up_if_used(int &users) noexcept {
  int seen = detail::count_of(users);
  if (__builtin_is_constant_evaluated() || detail::is_alone()) {
    users += seen != 0 ? 1 : 0;
    return seen != 0;
  }
  while (seen != 0 &&
         !__atomic_compare_exchange_n(&users, &seen, seen + 1, true,
                                      __ATOMIC_ACQ_REL, __ATOMIC_RELAXED)) {
  }
  return seen != 0;
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
