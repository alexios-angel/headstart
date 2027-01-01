#ifndef HEADSTART_DETAIL_ATOMIC_OPERATIONS_HPP
#define HEADSTART_DETAIL_ATOMIC_OPERATIONS_HPP

#include "arithmetic.hpp"
#include "blocks.hpp"
#include "target.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Atomic operations on a variable of any type. <atomic> is made of them, and
/// so is everything that lets threads wait for each other.
///
/// A constant has only one thread. There each of them does what the same line
/// would do without atomics. The functions that begin with `real_` are for run
/// time.

namespace headstart {
inline namespace HEADSTART_ABI {

/// What other threads see of the things that a thread did before an atomic
/// operation, and of those that it does later.
enum class memory_order : int {
  relaxed,
  consume,
  acquire,
  release,
  acq_rel,
  seq_cst,
};
/// The same names as in C.
inline constexpr memory_order memory_order_relaxed = memory_order::relaxed;
inline constexpr memory_order memory_order_consume = memory_order::consume;
inline constexpr memory_order memory_order_acquire = memory_order::acquire;
inline constexpr memory_order memory_order_release = memory_order::release;
inline constexpr memory_order memory_order_acq_rel = memory_order::acq_rel;
inline constexpr memory_order memory_order_seq_cst = memory_order::seq_cst;

namespace detail::atoms {

/// Whether the processor can exchange a T in one step. If not, a lock guards
/// each operation. If nothing has an alignment as large as a T, GCC says yes
/// but calls a function of another library.
template <class T>
inline constexpr bool lock_free = sizeof(T) <= __BIGGEST_ALIGNMENT__ &&
                                  __atomic_always_lock_free(sizeof(T), nullptr);

template <class T> inline constexpr bool is_address = false;
template <class T> inline constexpr bool is_address<T *> = true;

/// A number from 0 to 63 for each address.
inline size_t slot_of(const volatile void *place) noexcept {
  const auto number = reinterpret_cast<size_t>(place);
  return ((number >> 3U) ^ (number >> 9U)) % 64;
}

// ponytail: they spin. A lock that sleeps is better if somebody shares large
// objects between many threads.
HEADSTART_ONE_PER_PROGRAM inline int locks[64];
/// As long as this lives, no other thread uses an object at the same slot.
class slot_lock {
public:
  template <class T>
  explicit slot_lock(const volatile T &place) noexcept
      : lock_(locks[atoms::slot_of(__builtin_addressof(place))]) {
    while (__atomic_exchange_n(&lock_, 1, __ATOMIC_SEQ_CST) != 0) {
      system::give_way();
    }
  }
  slot_lock(const slot_lock &) = delete;
  slot_lock &operator=(const slot_lock &) = delete;
  ~slot_lock() { __atomic_store_n(&lock_, 0, __ATOMIC_SEQ_CST); }

private:
  int &lock_;
};

#if HEADSTART_HAS_BUILTIN(__builtin_clear_padding)
/// Whether there may be bytes between the members of an object, or behind the
/// ten bytes of a long double.
template <class T>
inline constexpr bool has_padding =
    !__has_unique_object_representations(T) && !(is_float<T> && sizeof(T) <= 8);
/// Gives these bytes the value 0, so that two objects with the same members
/// have the same bytes.
template <class T> void clear_padding([[maybe_unused]] T &value) noexcept {
  if constexpr (has_padding<T>) {
    __builtin_clear_padding(__builtin_addressof(value));
  }
}
#else
/// This compiler can't clear them, so they count. An exchange may fail because
/// of them, but then it tells all bytes, and the next one works. A thread that
/// waits may go on too early.
template <class T> inline constexpr bool has_padding = false;
template <class T> void clear_padding(T &) noexcept {}
#endif
/// Whether two objects have the same bytes, but for the ones between members.
template <class T> bool real_same(const T &a, const T &b) noexcept {
  if constexpr (has_padding<T>) {
    T x = a;
    T y = b;
    atoms::clear_padding(x);
    atoms::clear_padding(y);
    return detail::compare_bytes(__builtin_addressof(x), __builtin_addressof(y),
                                 sizeof(T)) == 0;
  } else {
    return detail::compare_bytes(__builtin_addressof(a), __builtin_addressof(b),
                                 sizeof(T)) == 0;
  }
}
#if HEADSTART_HAS_BUILTIN(__builtin_bit_cast) || HEADSTART_MSVC
/// Whether a constant can look at the bytes of a T.
template <class T>
inline constexpr bool shows_bytes = __has_unique_object_representations(T) ||
                                    is_same_v<T, float> || is_same_v<T, double>;
template <class T> constexpr bool known_same_bytes(const T &a, const T &b) {
  struct bytes {
    unsigned char all[sizeof(T)];
  };
  const auto x = __builtin_bit_cast(bytes, a);
  const auto y = __builtin_bit_cast(bytes, b);
  size_t same = 0;
  while (same != sizeof(T) && x.all[same] == y.all[same]) {
    ++same;
  }
  return same == sizeof(T);
}
#else
template <class T> inline constexpr bool shows_bytes = false;
template <class T> bool known_same_bytes(const T &, const T &);
#endif
template <class T, class = void> inline constexpr bool has_equal = false;
template <class T>
inline constexpr bool has_equal<
    T, void_t<decltype(detail::as_bool(declval<T &>() == declval<T &>()))>> =
    true;
/// It isn't constexpr, so a compiler shows its name.
inline bool a_constant_cannot_compare_this_type_without_an_equal() {
  return false;
}
/// The same in a constant.
template <class T> constexpr bool known_same(const T &a, const T &b) noexcept {
  if constexpr (shows_bytes<T>) {
    return atoms::known_same_bytes(a, b);
  } else if constexpr (has_equal<T>) {
    return a == b;
  } else {
    return a_constant_cannot_compare_this_type_without_an_equal();
  }
}
/// Whether two values are the same. That isn't always what == says: 0.0 and
/// -0.0 are different here, and a class may have no ==.
template <class T> constexpr bool same(const T &a, const T &b) noexcept {
  if constexpr (is_integer<T> || is_address<T> || __is_enum(T)) {
    return a == b;
  } else if (is_constant_evaluated()) {
    return atoms::known_same(a, b);
  } else {
    return atoms::real_same(a, b);
  }
}

/// A whole number that stands for an object with as many bytes. clang wants to
/// see from the type that it is aligned, and that a bool is only 0 or 1.
template <class T, size_t Alignment = sizeof(T)> struct stand_in {
#if HEADSTART_GCC || HEADSTART_MSVC
  using number = typename sized_integer<sizeof(T)>::without_sign;
#else
  using number = conditional_t<is_same_v<T, bool>, bool,
                               typename sized_integer<sizeof(T)>::without_sign>;
#endif
#if HEADSTART_MSVC
  using type = number;
#else
  using type __attribute__((__may_alias__, __aligned__(Alignment))) = number;
#endif
};
template <class T> using bits_of = typename stand_in<T>::type;

/// An object as the number that stands for it, and the number of a value.
template <class T> volatile bits_of<T> *bits_at(volatile T &place) noexcept {
  return reinterpret_cast<volatile bits_of<T> *>(__builtin_addressof(place));
}
template <class T> bits_of<T> to_bits(const T &value) noexcept {
  bits_of<T> bits = 0;
  detail::copy_bytes(
      &bits, static_cast<const void *>(__builtin_addressof(value)), sizeof(T));
  return bits;
}
/// Space for a T that isn't there yet.
template <class T> union space {
  space() noexcept : nothing() {}
  char nothing;
  T value;
};
/// A T from its bytes.
template <class T> T from_bytes(const volatile void *bytes) noexcept {
  space<T> result;
  detail::copy_bytes(static_cast<void *>(__builtin_addressof(result.value)),
                     const_cast<const void *>(bytes), sizeof(T));
  return result.value;
}
template <class T> void write(volatile T &place, const T &value) noexcept {
  detail::copy_bytes(
      static_cast<void *>(const_cast<T *>(__builtin_addressof(place))),
      static_cast<const void *>(__builtin_addressof(value)), sizeof(T));
}

template <class T>
bits_of<T> load_bits(const volatile T &place, memory_order order) noexcept {
  return __atomic_load_n(
      atoms::bits_at(const_cast<volatile remove_cv_t<T> &>(place)),
      static_cast<int>(order));
}
template <class T>
T real_load(const volatile T &place, memory_order order) noexcept {
  if constexpr (lock_free<T>) {
    const bits_of<T> bits = atoms::load_bits(place, order);
    return atoms::from_bytes<T>(&bits);
  } else {
    const slot_lock guard(place);
    return atoms::from_bytes<T>(__builtin_addressof(place));
  }
}
template <class T>
void real_store(volatile T &place, T desired, memory_order order) noexcept {
  atoms::clear_padding(desired);
  if constexpr (lock_free<T>) {
    __atomic_store_n(atoms::bits_at(place), atoms::to_bits(desired),
                     static_cast<int>(order));
  } else {
    const slot_lock guard(place);
    atoms::write(place, desired);
  }
}
template <class T>
T real_exchange(volatile T &place, T desired, memory_order order) noexcept {
  atoms::clear_padding(desired);
  if constexpr (lock_free<T>) {
    const bits_of<T> old =
        __atomic_exchange_n(atoms::bits_at(place), atoms::to_bits(desired),
                            static_cast<int>(order));
    return atoms::from_bytes<T>(&old);
  } else {
    const slot_lock guard(place);
    const T old = atoms::from_bytes<T>(__builtin_addressof(place));
    atoms::write(place, desired);
    return old;
  }
}

/// The two orders of an exchange that may fail, and whether it may fail without
/// a reason.
struct attempt {
  memory_order success;
  memory_order failure;
  bool weak = false;
};
/// Without an order for failure it is the same one, but for the part that is
/// about the store.
constexpr attempt attempt_of(memory_order order, bool weak) noexcept {
  return {
      order,
      order == memory_order::acq_rel   ? memory_order::acquire
      : order == memory_order::release ? memory_order::relaxed
                                       : order,
      weak,
  };
}

/// An exchange of objects that have no other bytes than those of their members.
template <class T>
bool exchange_bytes(volatile T &place, T &expected, const T &desired,
                    attempt how) noexcept {
  return __atomic_compare_exchange_n(
      atoms::bits_at(place),
      reinterpret_cast<typename stand_in<T, alignof(T)>::type *>(
          __builtin_addressof(expected)),
      atoms::to_bits(desired), how.weak, static_cast<int>(how.success),
      static_cast<int>(how.failure));
}
/// The same for objects that do. One that no atomic has written may have any
/// padding. Then the next try expects it.
template <class T>
bool exchange_members(volatile T &place, T &expected, const T &desired,
                      attempt how) noexcept {
  T now = expected;
  atoms::clear_padding(now);
  while (!atoms::exchange_bytes(place, now, desired, how)) {
    if (!atoms::real_same(now, expected)) {
      atoms::write(expected, now);
      return false;
    }
  }
  return true;
}
template <class T>
bool real_compare_exchange(volatile T &place, T &expected, T desired,
                           attempt how) noexcept {
  atoms::clear_padding(desired);
  if constexpr (lock_free<T> && has_padding<T>) {
    return atoms::exchange_members(place, expected, desired, how);
  } else if constexpr (lock_free<T>) {
    return atoms::exchange_bytes(place, expected, desired, how);
  } else {
    const slot_lock guard(place);
    T &now = const_cast<T &>(place); // A copy may have other padding.
    const bool done = atoms::real_same(now, expected);
    atoms::write(done ? now : expected, done ? desired : now);
    return done;
  }
}

/// What a fetch function does with the value.
enum class change { plus, minus, bit_and, bit_or, bit_xor };

template <change What, class A, class B>
constexpr auto combine(A a, B b) noexcept {
  if constexpr (What == change::plus) {
    return a + b;
  } else if constexpr (What == change::minus) {
    return a - b;
  } else if constexpr (What == change::bit_and) {
    return a & b;
  } else if constexpr (What == change::bit_or) {
    return a | b;
  } else {
    return a ^ b;
  }
}
/// The value after a change. Behind the largest whole number comes the smallest
/// one, so this is worked out without a sign. Small ones become an int anyway.
template <change What, class T, class With>
constexpr T changed(T old, With with) noexcept {
  if constexpr (is_integer<T> && sizeof(T) >= sizeof(int)) {
    using number = typename sized_integer<sizeof(T)>::without_sign;
    return static_cast<T>(atoms::combine<What>(static_cast<number>(old),
                                               static_cast<number>(with)));
  } else {
    return static_cast<T>(atoms::combine<What>(old, with));
  }
}

template <change What, class T, class With>
T real_fetch(volatile T &place, With with, memory_order order) noexcept {
  const int how = static_cast<int>(order);
  if constexpr (!lock_free<T> || is_float<T>) {
    T old = atoms::real_load(place, memory_order::relaxed);
    while (!atoms::real_compare_exchange(
        place, old, atoms::changed<What>(old, with),
        {order, memory_order::relaxed, true})) {
    }
    return old;
  } else if constexpr (is_address<T>) {
    const auto bytes = with * static_cast<ptrdiff_t>(sizeof(*place));
    return What == change::plus
               ? __atomic_fetch_add(__builtin_addressof(place), bytes, how)
               : __atomic_fetch_sub(__builtin_addressof(place), bytes, how);
  } else {
    const auto bits = static_cast<bits_of<T>>(with);
    if constexpr (What == change::plus) {
      return static_cast<T>(
          __atomic_fetch_add(atoms::bits_at(place), bits, how));
    } else if constexpr (What == change::minus) {
      return static_cast<T>(
          __atomic_fetch_sub(atoms::bits_at(place), bits, how));
    } else if constexpr (What == change::bit_and) {
      return static_cast<T>(
          __atomic_fetch_and(atoms::bits_at(place), bits, how));
    } else if constexpr (What == change::bit_or) {
      return static_cast<T>(
          __atomic_fetch_or(atoms::bits_at(place), bits, how));
    } else {
      return static_cast<T>(
          __atomic_fetch_xor(atoms::bits_at(place), bits, how));
    }
  }
}

template <class T>
constexpr T load(const T &place, memory_order order) noexcept {
  return is_constant_evaluated() ? place : atoms::real_load(place, order);
}
template <class T>
constexpr void store(T &place, type_identity_t<T> desired,
                     memory_order order) noexcept {
  if (is_constant_evaluated()) {
    place = desired;
  } else {
    atoms::real_store(place, desired, order);
  }
}
template <class T>
constexpr T exchange(T &place, type_identity_t<T> desired,
                     memory_order order) noexcept {
  if (is_constant_evaluated()) {
    const T old = place;
    place = desired;
    return old;
  }
  return atoms::real_exchange(place, desired, order);
}
template <class T>
constexpr bool compare_exchange(T &place, T &expected,
                                type_identity_t<T> desired,
                                attempt how) noexcept {
  if (is_constant_evaluated()) {
    if (atoms::same(place, expected)) {
      place = desired;
      return true;
    }
    expected = place;
    return false;
  }
  return atoms::real_compare_exchange(place, expected, desired, how);
}
template <change What, class T, class With>
constexpr T fetch(T &place, With with, memory_order order) noexcept {
  if (is_constant_evaluated()) {
    const T old = place;
    place = atoms::changed<What>(old, with);
    return old;
  }
  return atoms::real_fetch<What>(place, with, order);
}

} // namespace detail::atoms
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
