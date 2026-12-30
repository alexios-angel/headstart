#ifndef HEADSTART_DETAIL_MOVABLE_LOCK_HPP
#define HEADSTART_DETAIL_MOVABLE_LOCK_HPP

#include "deadline.hpp"
#include "error_code.hpp"
#include "raise.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What unique_lock and shared_lock have in common: they lock something, unlock
/// it at the end of their life, and may hand it on to another one before.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Says that a lock shall not lock yet.
struct defer_lock_t {
  explicit defer_lock_t() = default;
};
/// Says that a lock shall only try it.
struct try_to_lock_t {
  explicit try_to_lock_t() = default;
};
/// Says that the thread has locked already.
struct adopt_lock_t {
  explicit adopt_lock_t() = default;
};
inline constexpr defer_lock_t defer_lock{};
inline constexpr try_to_lock_t try_to_lock{};
inline constexpr adopt_lock_t adopt_lock{};

namespace detail {

/// How to lock for one thread alone.
struct lock_alone {
  template <class Mutex> static constexpr void lock(Mutex &mutex) {
    mutex.lock();
  }
  template <class Mutex> static constexpr bool try_lock(Mutex &mutex) {
    return mutex.try_lock();
  }
  template <class Mutex, class Duration>
  static constexpr bool try_for(Mutex &mutex, const Duration &longest) {
    return mutex.try_lock_for(longest);
  }
  template <class Mutex, class Moment>
  static constexpr bool try_until(Mutex &mutex, const Moment &when) {
    return mutex.try_lock_until(when);
  }
  template <class Mutex> static constexpr void unlock(Mutex &mutex) {
    mutex.unlock();
  }
};

template <class Mutex, class How> class movable_lock {
public:
  using mutex_type = Mutex;

  constexpr movable_lock() noexcept = default;
  constexpr explicit movable_lock(Mutex &mutex)
      : mutex_(__builtin_addressof(mutex)), owns_(true) {
    How::lock(mutex);
  }
  constexpr movable_lock(Mutex &mutex, defer_lock_t) noexcept
      : mutex_(__builtin_addressof(mutex)) {}
  constexpr movable_lock(Mutex &mutex, adopt_lock_t) noexcept
      : mutex_(__builtin_addressof(mutex)), owns_(true) {}
  constexpr movable_lock(Mutex &mutex, try_to_lock_t)
      : mutex_(__builtin_addressof(mutex)), owns_(How::try_lock(mutex)) {}
  template <class Duration, duration_only<Duration> = 0>
  constexpr movable_lock(Mutex &mutex, const Duration &longest)
      : mutex_(__builtin_addressof(mutex)),
        owns_(How::try_for(mutex, longest)) {}
  template <class Moment, class = void, moment_only<Moment> = 0>
  constexpr movable_lock(Mutex &mutex, const Moment &when)
      : mutex_(__builtin_addressof(mutex)), owns_(How::try_until(mutex, when)) {
  }

  constexpr movable_lock(movable_lock &&other) noexcept
      : mutex_(other.mutex_), owns_(other.owns_) {
    other.forget();
  }
  constexpr movable_lock &operator=(movable_lock &&other) noexcept {
    movable_lock(static_cast<movable_lock &&>(other)).swap(*this);
    return *this;
  }
  HEADSTART_CONSTEXPR20 ~movable_lock() {
    if (owns_) {
      How::unlock(*mutex_);
    }
  }

  constexpr void lock() {
    expect_free();
    How::lock(*mutex_);
    owns_ = true;
  }
  constexpr bool try_lock() {
    expect_free();
    owns_ = How::try_lock(*mutex_);
    return owns_;
  }
  template <class Duration> constexpr bool try_lock_for(const Duration &most) {
    expect_free();
    owns_ = How::try_for(*mutex_, most);
    return owns_;
  }
  template <class Moment> constexpr bool try_lock_until(const Moment &when) {
    expect_free();
    owns_ = How::try_until(*mutex_, when);
    return owns_;
  }
  constexpr void unlock() {
    if (!owns_) {
      refuse(errc::operation_not_permitted);
    }
    How::unlock(*mutex_);
    owns_ = false;
  }

  constexpr void swap(movable_lock &other) noexcept {
    Mutex *const mutex = mutex_;
    const bool owned = owns_;
    mutex_ = other.mutex_;
    owns_ = other.owns_;
    other.mutex_ = mutex;
    other.owns_ = owned;
  }
  /// Gives the mutex away as it is. Whoever takes it has to unlock it.
  constexpr Mutex *release() noexcept {
    Mutex *const mutex = mutex_;
    forget();
    return mutex;
  }

  [[nodiscard]] constexpr bool owns_lock() const noexcept { return owns_; }
  constexpr explicit operator bool() const noexcept { return owns_; }
  [[nodiscard]] constexpr Mutex *mutex() const noexcept { return mutex_; }

private:
  constexpr void forget() noexcept {
    mutex_ = nullptr;
    owns_ = false;
  }
  constexpr void expect_free() const {
    if (mutex_ == nullptr) {
      refuse(errc::operation_not_permitted);
    }
    if (owns_) {
      refuse(errc::resource_deadlock_would_occur);
    }
  }
  [[noreturn]] static HEADSTART_CONSTEXPR_THROW void refuse(errc error) {
    detail::raise<system_error>(known_error{error});
  }

  Mutex *mutex_ = nullptr;
  bool owns_ = false;
};

} // namespace detail

/// Locks a mutex, and unlocks it at the end of its life, if it isn't unlocked
/// then. Unlike a lock_guard it can be moved, unlocked and locked again.
template <class Mutex>
class [[nodiscard]] unique_lock
    : public detail::movable_lock<Mutex, detail::lock_alone> {
public:
  using detail::movable_lock<Mutex, detail::lock_alone>::movable_lock;
};
template <class Mutex, class... How>
unique_lock(Mutex &, How...) -> unique_lock<Mutex>;

template <class Mutex>
constexpr void swap(unique_lock<Mutex> &a, unique_lock<Mutex> &b) noexcept {
  a.swap(b);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
