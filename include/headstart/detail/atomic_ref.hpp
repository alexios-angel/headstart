#ifndef HEADSTART_DETAIL_ATOMIC_REF_HPP
#define HEADSTART_DETAIL_ATOMIC_REF_HPP

#include "atomic_wait.hpp"
#include "raise.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// atomic_ref, which makes an ordinary object atomic for a while.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {
using atoms::change;

/// What an atomic_ref can do for an object of every type.
template <class T> struct ref_base {
  static_assert(
      __is_trivially_copyable(T),
      "headstart::atomic_ref<T>: T is a type whose bytes can be copied");
  using value_type = T;
  using order = memory_order;

  /// Whether no operation needs a lock.
  static constexpr bool is_always_lock_free = atoms::lock_free<T>;
  /// The address of the object has to be a multiple of this.
  static constexpr size_t required_alignment = is_always_lock_free &&
                                                       sizeof(T) > alignof(T)
                                                   ? sizeof(T)
                                                   : alignof(T);
  [[nodiscard]] constexpr bool is_lock_free() const noexcept {
    return is_always_lock_free;
  }

  constexpr explicit ref_base(T &object) noexcept
      : place_(__builtin_addressof(object)) {
    HEADSTART_EXPECT(
        is_constant_evaluated() ||
            reinterpret_cast<size_t>(place_) % required_alignment == 0,
        "atomic_ref: the object isn't aligned");
  }
  constexpr ref_base(const ref_base &) noexcept = default;
  ref_base &operator=(const ref_base &) = delete;

  /// The object itself. While there is an atomic_ref to it, nobody may use it.
  [[nodiscard]] constexpr T *address() const noexcept { return place_; }

  /// Writes the value.
  constexpr void store(T desired, order how = order::seq_cst) const noexcept {
    atoms::store(*place_, desired, how);
  }
  /// Reads the value.
  [[nodiscard]] constexpr T load(order how = order::seq_cst) const noexcept {
    return atoms::load(*place_, how);
  }
  constexpr operator T() const noexcept { return load(); }
  /// Writes a value and gives the one before.
  constexpr T exchange(T desired, order how = order::seq_cst) const noexcept {
    return atoms::exchange(*place_, desired, how);
  }

  /// Writes a value if the one before is the expected one. If not, it puts that
  /// one into `expected` and says false. The weak one may do so for no reason.
  constexpr bool compare_exchange_weak(T &expected, T desired, order success,
                                       order failure) const noexcept {
    return atoms::compare_exchange(*place_, expected, desired,
                                   {success, failure, true});
  }
  constexpr bool
  compare_exchange_weak(T &expected, T desired,
                        order how = order::seq_cst) const noexcept {
    return atoms::compare_exchange(*place_, expected, desired,
                                   atoms::attempt_of(how, true));
  }
  constexpr bool compare_exchange_strong(T &expected, T desired, order success,
                                         order failure) const noexcept {
    return atoms::compare_exchange(*place_, expected, desired,
                                   {success, failure});
  }
  constexpr bool
  compare_exchange_strong(T &expected, T desired,
                          order how = order::seq_cst) const noexcept {
    return atoms::compare_exchange(*place_, expected, desired,
                                   atoms::attempt_of(how, false));
  }

  /// Sleeps until there is another value than `old`, and somebody says so.
  constexpr void wait(T old, order how = order::seq_cst) const noexcept {
    atoms::wait(*place_, old, how);
  }
  /// Says that there is another value, to one thread that waits or to all.
  constexpr void notify_one() const noexcept { atoms::notify(*place_, false); }
  constexpr void notify_all() const noexcept { atoms::notify(*place_, true); }

protected:
  template <change What, class With>
  constexpr T fetch(With with, order how = order::seq_cst) const noexcept {
    return atoms::fetch<What>(*place_, with, how);
  }

private:
  T *place_;
};

/// Adds + and -, for numbers and for pointers.
template <class T, class With> struct ref_sum : ref_base<T> {
  using typename ref_base<T>::order;
  using ref_base<T>::ref_base;
  using difference_type = With;
  /// Adds something and gives the value before.
  constexpr T fetch_add(With with, order how = order::seq_cst) const noexcept {
    return this->template fetch<change::plus>(with, how);
  }
  constexpr T fetch_sub(With with, order how = order::seq_cst) const noexcept {
    return this->template fetch<change::minus>(with, how);
  }
  /// The same, but they give the new value.
  constexpr T operator+=(With with) const noexcept {
    return atoms::changed<change::plus>(fetch_add(with), with);
  }
  constexpr T operator-=(With with) const noexcept {
    return atoms::changed<change::minus>(fetch_sub(with), with);
  }
};
/// Adds ++ and --, which floating point doesn't have.
template <class T, class With> struct ref_steps : ref_sum<T, With> {
  using ref_sum<T, With>::ref_sum;
  /// One step further or back. The first two give the new value.
  constexpr T operator++() const noexcept { return *this += 1; }
  constexpr T operator--() const noexcept { return *this -= 1; }
  constexpr T operator++(int) const noexcept { return this->fetch_add(1); }
  constexpr T operator--(int) const noexcept { return this->fetch_sub(1); }
};
/// Adds &, | and ^, for whole numbers only.
template <class T> struct ref_bits : ref_steps<T, T> {
  using typename ref_base<T>::order;
  using ref_steps<T, T>::ref_steps;
  /// Changes bits and gives the value before.
  constexpr T fetch_and(T with, order how = order::seq_cst) const noexcept {
    return this->template fetch<change::bit_and>(with, how);
  }
  constexpr T fetch_or(T with, order how = order::seq_cst) const noexcept {
    return this->template fetch<change::bit_or>(with, how);
  }
  constexpr T fetch_xor(T with, order how = order::seq_cst) const noexcept {
    return this->template fetch<change::bit_xor>(with, how);
  }
  /// The same, but they give the new value.
  constexpr T operator&=(T with) const noexcept {
    return atoms::changed<change::bit_and>(fetch_and(with), with);
  }
  constexpr T operator|=(T with) const noexcept {
    return atoms::changed<change::bit_or>(fetch_or(with), with);
  }
  constexpr T operator^=(T with) const noexcept {
    return atoms::changed<change::bit_xor>(fetch_xor(with), with);
  }
};
/// What a T can do.
template <class T>
using ref_kind = conditional_t<
    is_integer<T> && !is_same_v<T, bool>, ref_bits<T>,
    conditional_t<is_float<T>, ref_sum<T, T>,
                  conditional_t<atoms::is_address<T>, ref_steps<T, ptrdiff_t>,
                                ref_base<T>>>>;
} // namespace detail

/// Atomic operations on an ordinary object. As long as there is one of these,
/// all threads have to use the object through an atomic_ref.
template <class T> struct atomic_ref : detail::ref_kind<T> {
  constexpr explicit atomic_ref(T &object) noexcept
      : detail::ref_kind<T>(object) {}
  explicit atomic_ref(T &&object) = delete;
  constexpr atomic_ref(const atomic_ref &) noexcept = default;
  atomic_ref &operator=(const atomic_ref &) = delete;
  /// Writes the value and gives it back.
  constexpr T operator=(T desired) const noexcept {
    this->store(desired);
    return desired;
  }
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
