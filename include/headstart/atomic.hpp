#ifndef HEADSTART_ATOMIC_HPP
#define HEADSTART_ATOMIC_HPP

#include "cstdint.hpp"
#include "detail/atomic_functions.hpp"
#include "detail/atomic_ref.hpp"
#include "detail/atomic_wait.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Objects that several threads may use at the same time without a lock, as in
/// <atomic>. All of them also work in a constant, which has only one thread.
///
/// Each function of `atomic` is there twice: for an object, and for a volatile
/// one, which no constant can use.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
using atoms::change;

/// What an atomic of every type can do.
template <class T> struct atomic_base {
  static_assert(__is_trivially_copyable(T) && is_same_v<T, remove_cv_t<T>>,
                "headstart::atomic<T>: T is a type whose bytes can be copied, "
                "and neither const nor volatile");
  using value_type = T;
  using order = memory_order;

  /// Whether no operation needs a lock.
  static constexpr bool is_always_lock_free = atoms::lock_free<T>;
  [[nodiscard]] constexpr bool is_lock_free() const noexcept {
    return is_always_lock_free;
  }
  [[nodiscard]] bool is_lock_free() const volatile noexcept {
    return is_always_lock_free;
  }

  atomic_base(const atomic_base &) = delete;
  atomic_base &operator=(const atomic_base &) = delete;

  /// Writes the value.
  constexpr void store(T desired, order how = order::seq_cst) noexcept {
    atoms::store(value_, desired, how);
  }
  void store(T desired, order how = order::seq_cst) volatile noexcept {
    atoms::real_store(value_, desired, how);
  }
  /// Reads the value.
  [[nodiscard]] constexpr T load(order how = order::seq_cst) const noexcept {
    return atoms::load(value_, how);
  }
  [[nodiscard]] T load(order how = order::seq_cst) const volatile noexcept {
    return atoms::real_load(value_, how);
  }
  constexpr operator T() const noexcept { return load(); }
  operator T() const volatile noexcept { return load(); }

  /// Writes a value and gives the one before.
  constexpr T exchange(T desired, order how = order::seq_cst) noexcept {
    return atoms::exchange(value_, desired, how);
  }
  T exchange(T desired, order how = order::seq_cst) volatile noexcept {
    return atoms::real_exchange(value_, desired, how);
  }

  /// Writes a value if the one before is the expected one. If not, it puts that
  /// one into `expected` and says false. This one may also do so for no reason,
  /// but costs less in a loop on some processors.
  constexpr bool compare_exchange_weak(T &expected, T desired, order success,
                                       order failure) noexcept {
    return atoms::compare_exchange(value_, expected, desired,
                                   {success, failure, true});
  }
  bool compare_exchange_weak(T &expected, T desired, order success,
                             order failure) volatile noexcept {
    return atoms::real_compare_exchange(value_, expected, desired,
                                        {success, failure, true});
  }
  constexpr bool compare_exchange_weak(T &expected, T desired,
                                       order how = order::seq_cst) noexcept {
    return atoms::compare_exchange(value_, expected, desired,
                                   atoms::attempt_of(how, true));
  }
  bool compare_exchange_weak(T &expected, T desired,
                             order how = order::seq_cst) volatile noexcept {
    return atoms::real_compare_exchange(value_, expected, desired,
                                        atoms::attempt_of(how, true));
  }
  /// The same, but it only fails if there was another value.
  constexpr bool compare_exchange_strong(T &expected, T desired, order success,
                                         order failure) noexcept {
    return atoms::compare_exchange(value_, expected, desired,
                                   {success, failure});
  }
  bool compare_exchange_strong(T &expected, T desired, order success,
                               order failure) volatile noexcept {
    return atoms::real_compare_exchange(value_, expected, desired,
                                        {success, failure});
  }
  constexpr bool compare_exchange_strong(T &expected, T desired,
                                         order how = order::seq_cst) noexcept {
    return atoms::compare_exchange(value_, expected, desired,
                                   atoms::attempt_of(how, false));
  }
  bool compare_exchange_strong(T &expected, T desired,
                               order how = order::seq_cst) volatile noexcept {
    return atoms::real_compare_exchange(value_, expected, desired,
                                        atoms::attempt_of(how, false));
  }

  /// Sleeps until there is another value than `old`, and somebody says so. In a
  /// constant nobody can, so it is an error to wait there.
  constexpr void wait(T old, order how = order::seq_cst) const noexcept {
    atoms::wait(value_, old, how);
  }
  void wait(T old, order how = order::seq_cst) const volatile noexcept {
    atoms::real_wait(value_, old, how);
  }
  /// Says that there is another value, to one thread that waits or to all.
  constexpr void notify_one() noexcept { atoms::notify(value_, false); }
  void notify_one() volatile noexcept { atoms::real_notify(value_, false); }
  constexpr void notify_all() noexcept { atoms::notify(value_, true); }
  void notify_all() volatile noexcept { atoms::real_notify(value_, true); }

protected:
  constexpr atomic_base() noexcept(is_nothrow_constructible_v<T>) : value_() {}
  constexpr atomic_base(T desired) noexcept : value_(desired) {
    if (!is_constant_evaluated()) {
      atoms::clear_padding(value_);
    }
  }
  template <change What, class With>
  constexpr T fetch(With with, order how = order::seq_cst) noexcept {
    return atoms::fetch<What>(value_, with, how);
  }
  template <change What, class With>
  T fetch(With with, order how = order::seq_cst) volatile noexcept {
    return atoms::real_fetch<What>(value_, with, how);
  }

private:
  alignas(atoms::lock_free<T> && sizeof(T) > alignof(T) ? sizeof(T)
                                                        : alignof(T)) T value_;
};

/// Adds + and -, for numbers and for pointers.
template <class T, class With> struct atomic_sum : atomic_base<T> {
  using typename atomic_base<T>::order;
  using atomic_base<T>::atomic_base;
  using difference_type = With;
  /// Adds something and gives the value before.
  constexpr T fetch_add(With with, order how = order::seq_cst) noexcept {
    return this->template fetch<change::plus>(with, how);
  }
  T fetch_add(With with, order how = order::seq_cst) volatile noexcept {
    return this->template fetch<change::plus>(with, how);
  }
  constexpr T fetch_sub(With with, order how = order::seq_cst) noexcept {
    return this->template fetch<change::minus>(with, how);
  }
  T fetch_sub(With with, order how = order::seq_cst) volatile noexcept {
    return this->template fetch<change::minus>(with, how);
  }
  /// The same, but they give the new value.
  constexpr T operator+=(With with) noexcept {
    return atoms::changed<change::plus>(fetch_add(with), with);
  }
  T operator+=(With with) volatile noexcept {
    return atoms::changed<change::plus>(fetch_add(with), with);
  }
  constexpr T operator-=(With with) noexcept {
    return atoms::changed<change::minus>(fetch_sub(with), with);
  }
  T operator-=(With with) volatile noexcept {
    return atoms::changed<change::minus>(fetch_sub(with), with);
  }
};
/// Adds ++ and --, which floating point doesn't have.
template <class T, class With> struct atomic_steps : atomic_sum<T, With> {
  using atomic_sum<T, With>::atomic_sum;
  /// One step further or back. The first two give the new value.
  constexpr T operator++() noexcept { return *this += 1; }
  constexpr T operator--() noexcept { return *this -= 1; }
  T operator++() volatile noexcept { return *this += 1; }
  T operator--() volatile noexcept { return *this -= 1; }
  constexpr T operator++(int) noexcept { return this->fetch_add(1); }
  constexpr T operator--(int) noexcept { return this->fetch_sub(1); }
  T operator++(int) volatile noexcept { return this->fetch_add(1); }
  T operator--(int) volatile noexcept { return this->fetch_sub(1); }
};
/// Adds &, | and ^, for whole numbers only.
template <class T> struct atomic_bits : atomic_steps<T, T> {
  using typename atomic_base<T>::order;
  using atomic_steps<T, T>::atomic_steps;
  /// Changes bits and gives the value before.
  constexpr T fetch_and(T with, order how = order::seq_cst) noexcept {
    return this->template fetch<change::bit_and>(with, how);
  }
  T fetch_and(T with, order how = order::seq_cst) volatile noexcept {
    return this->template fetch<change::bit_and>(with, how);
  }
  constexpr T fetch_or(T with, order how = order::seq_cst) noexcept {
    return this->template fetch<change::bit_or>(with, how);
  }
  T fetch_or(T with, order how = order::seq_cst) volatile noexcept {
    return this->template fetch<change::bit_or>(with, how);
  }
  constexpr T fetch_xor(T with, order how = order::seq_cst) noexcept {
    return this->template fetch<change::bit_xor>(with, how);
  }
  T fetch_xor(T with, order how = order::seq_cst) volatile noexcept {
    return this->template fetch<change::bit_xor>(with, how);
  }
  /// The same, but they give the new value.
  constexpr T operator&=(T with) noexcept {
    return atoms::changed<change::bit_and>(fetch_and(with), with);
  }
  T operator&=(T with) volatile noexcept {
    return atoms::changed<change::bit_and>(fetch_and(with), with);
  }
  constexpr T operator|=(T with) noexcept {
    return atoms::changed<change::bit_or>(fetch_or(with), with);
  }
  T operator|=(T with) volatile noexcept {
    return atoms::changed<change::bit_or>(fetch_or(with), with);
  }
  constexpr T operator^=(T with) noexcept {
    return atoms::changed<change::bit_xor>(fetch_xor(with), with);
  }
  T operator^=(T with) volatile noexcept {
    return atoms::changed<change::bit_xor>(fetch_xor(with), with);
  }
};
/// What a T can do.
template <class T>
using atomic_kind = conditional_t<
    is_integer<T> && !is_same_v<T, bool>, atomic_bits<T>,
    conditional_t<is_float<T>, atomic_sum<T, T>,
                  conditional_t<atoms::is_address<T>,
                                atomic_steps<T, ptrdiff_t>, atomic_base<T>>>>;
} // namespace detail

/// An object that several threads may use at the same time. T is any type whose
/// bytes can be copied.
///
/// Bytes between the members of a T don't count. Only a compiler without
/// `__builtin_clear_padding`, such as GCC 10 and clang 18, can't tell them from
/// others: there an exchange may fail once, and a wait may end, because of
/// them.
template <class T> struct atomic : detail::atomic_kind<T> {
  /// Without a value it begins with T().
  template <class U = T, enable_if_t<is_constructible_v<U>, int> = 0>
  constexpr atomic() noexcept(is_nothrow_constructible_v<T>) {}
  constexpr atomic(T desired) noexcept : detail::atomic_kind<T>(desired) {}
  atomic(const atomic &) = delete;
  atomic &operator=(const atomic &) = delete;
  atomic &operator=(const atomic &) volatile = delete;
  /// Writes the value and gives it back.
  constexpr T operator=(T desired) noexcept {
    this->store(desired);
    return desired;
  }
  T operator=(T desired) volatile noexcept {
    this->store(desired);
    return desired;
  }
};

/// A flag that is set or clear.
struct atomic_flag {
  constexpr atomic_flag() noexcept = default;
  // ATOMIC_FLAG_INIT of C is {0}.
  constexpr atomic_flag(bool value) noexcept : value_(value) {}
  atomic_flag(const atomic_flag &) = delete;
  atomic_flag &operator=(const atomic_flag &) = delete;
  atomic_flag &operator=(const atomic_flag &) volatile = delete;

  /// Whether it is set.
  [[nodiscard]] constexpr bool
  test(memory_order how = memory_order::seq_cst) const noexcept {
    return value_.load(how);
  }
  [[nodiscard]] bool test(memory_order how = memory_order::seq_cst) const
      volatile noexcept {
    return value_.load(how);
  }
  /// Sets it and says whether it was set before.
  constexpr bool
  test_and_set(memory_order how = memory_order::seq_cst) noexcept {
    return value_.exchange(true, how);
  }
  bool
  test_and_set(memory_order how = memory_order::seq_cst) volatile noexcept {
    return value_.exchange(true, how);
  }
  constexpr void clear(memory_order how = memory_order::seq_cst) noexcept {
    value_.store(false, how);
  }
  void clear(memory_order how = memory_order::seq_cst) volatile noexcept {
    value_.store(false, how);
  }
  /// Sleeps while it is `old`, until somebody says that it isn't any more.
  constexpr void wait(bool old,
                      memory_order how = memory_order::seq_cst) const noexcept {
    value_.wait(old, how);
  }
  void wait(bool old, memory_order how = memory_order::seq_cst) const
      volatile noexcept {
    value_.wait(old, how);
  }
  constexpr void notify_one() noexcept { value_.notify_one(); }
  void notify_one() volatile noexcept { value_.notify_one(); }
  constexpr void notify_all() noexcept { value_.notify_all(); }
  void notify_all() volatile noexcept { value_.notify_all(); }

private:
  // Some processors can't exchange less than an int.
  atomic<conditional_t<detail::atoms::lock_free<bool>, bool, int>> value_{
      false};
};

namespace detail {
/// A flag, or a volatile one.
template <class Flag>
using flag_only = enable_if_t<is_same_v<remove_cv_t<Flag>, atomic_flag>, int>;
} // namespace detail

/// The members of atomic_flag as functions, which look the same in C.
template <class Flag, detail::flag_only<Flag> = 0>
constexpr bool atomic_flag_test(Flag *flag) noexcept {
  return flag->test();
}
template <class Flag, detail::flag_only<Flag> = 0>
constexpr bool atomic_flag_test_explicit(Flag *flag,
                                         memory_order how) noexcept {
  return flag->test(how);
}
template <class Flag, detail::flag_only<Flag> = 0>
constexpr bool atomic_flag_test_and_set(Flag *flag) noexcept {
  return flag->test_and_set();
}
template <class Flag, detail::flag_only<Flag> = 0>
constexpr bool atomic_flag_test_and_set_explicit(Flag *flag,
                                                 memory_order how) noexcept {
  return flag->test_and_set(how);
}
template <class Flag, detail::flag_only<Flag> = 0>
constexpr void atomic_flag_clear(Flag *flag) noexcept {
  flag->clear();
}
template <class Flag, detail::flag_only<Flag> = 0>
constexpr void atomic_flag_clear_explicit(Flag *flag,
                                          memory_order how) noexcept {
  flag->clear(how);
}
template <class Flag, detail::flag_only<Flag> = 0>
constexpr void atomic_flag_wait(Flag *flag, bool old) noexcept {
  flag->wait(old);
}
template <class Flag, detail::flag_only<Flag> = 0>
constexpr void atomic_flag_wait_explicit(Flag *flag, bool old,
                                         memory_order how) noexcept {
  flag->wait(old, how);
}
template <class Flag, detail::flag_only<Flag> = 0>
constexpr void atomic_flag_notify_one(Flag *flag) noexcept {
  flag->notify_one();
}
template <class Flag, detail::flag_only<Flag> = 0>
constexpr void atomic_flag_notify_all(Flag *flag) noexcept {
  flag->notify_all();
}

/// Orders what is before it and what is behind it for other threads, without an
/// atomic object.
constexpr void atomic_thread_fence(memory_order how) noexcept {
  if (!is_constant_evaluated()) {
    __atomic_thread_fence(static_cast<int>(how));
  }
}
/// The same for a signal that interrupts this thread. It keeps the compiler
/// from moving code, and costs nothing.
constexpr void atomic_signal_fence(memory_order how) noexcept {
  if (!is_constant_evaluated()) {
    __atomic_signal_fence(static_cast<int>(how));
  }
}
/// The same value, but what comes from it needs no memory_order_consume.
template <class T> constexpr T kill_dependency(T value) noexcept {
  return value;
}

/// Short names for the usual types.
using atomic_bool = atomic<bool>;
using atomic_char = atomic<char>;
using atomic_schar = atomic<signed char>;
using atomic_uchar = atomic<unsigned char>;
using atomic_short = atomic<short>;
using atomic_ushort = atomic<unsigned short>;
using atomic_int = atomic<int>;
using atomic_uint = atomic<unsigned>;
using atomic_long = atomic<long>;
using atomic_ulong = atomic<unsigned long>;
using atomic_llong = atomic<long long>;
using atomic_ullong = atomic<unsigned long long>;
#ifdef __cpp_char8_t
using atomic_char8_t = atomic<char8_t>;
#endif
using atomic_char16_t = atomic<char16_t>;
using atomic_char32_t = atomic<char32_t>;
using atomic_wchar_t = atomic<wchar_t>;
using atomic_int8_t = atomic<int8_t>;
using atomic_uint8_t = atomic<uint8_t>;
using atomic_int16_t = atomic<int16_t>;
using atomic_uint16_t = atomic<uint16_t>;
using atomic_int32_t = atomic<int32_t>;
using atomic_uint32_t = atomic<uint32_t>;
using atomic_int64_t = atomic<int64_t>;
using atomic_uint64_t = atomic<uint64_t>;
using atomic_int_least8_t = atomic<int_least8_t>;
using atomic_uint_least8_t = atomic<uint_least8_t>;
using atomic_int_least16_t = atomic<int_least16_t>;
using atomic_uint_least16_t = atomic<uint_least16_t>;
using atomic_int_least32_t = atomic<int_least32_t>;
using atomic_uint_least32_t = atomic<uint_least32_t>;
using atomic_int_least64_t = atomic<int_least64_t>;
using atomic_uint_least64_t = atomic<uint_least64_t>;
using atomic_int_fast8_t = atomic<int_fast8_t>;
using atomic_uint_fast8_t = atomic<uint_fast8_t>;
using atomic_int_fast16_t = atomic<int_fast16_t>;
using atomic_uint_fast16_t = atomic<uint_fast16_t>;
using atomic_int_fast32_t = atomic<int_fast32_t>;
using atomic_uint_fast32_t = atomic<uint_fast32_t>;
using atomic_int_fast64_t = atomic<int_fast64_t>;
using atomic_uint_fast64_t = atomic<uint_fast64_t>;
using atomic_intptr_t = atomic<intptr_t>;
using atomic_uintptr_t = atomic<uintptr_t>;
using atomic_size_t = atomic<size_t>;
using atomic_ptrdiff_t = atomic<ptrdiff_t>;
using atomic_intmax_t = atomic<intmax_t>;
using atomic_uintmax_t = atomic<uintmax_t>;
/// The types that wait fastest.
using atomic_signed_lock_free = atomic<int>;
using atomic_unsigned_lock_free = atomic<unsigned>;

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
