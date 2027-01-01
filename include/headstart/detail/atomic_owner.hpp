#ifndef HEADSTART_DETAIL_ATOMIC_OWNER_HPP
#define HEADSTART_DETAIL_ATOMIC_OWNER_HPP

#include "lock_word.hpp"
#include "shared_ptr.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A shared_ptr or a weak_ptr that several threads use at the same time.

namespace headstart {
inline namespace HEADSTART_ABI {

template <class T> struct atomic;

namespace detail {

/// Runs something while no other thread has this lock. A constant has only one
/// thread, and older compilers can't read a `mutable` lock there.
struct under_lock {
  lock_word &lock;

  template <class Act>
  HEADSTART_CONSTEXPR20 void operator()(const Act &act) const {
    if (HEADSTART_IN_CONSTANT20) {
      act();
      return;
    }
    lock.lock(atoms::no_end());
    act();
    lock.unlock();
  }
};
/// The same for an owner that has no lock of its own, by its address.
struct under_slot {
  const void *place;

  template <class Act>
  HEADSTART_CONSTEXPR20 void operator()(const Act &act) const {
    if (HEADSTART_IN_CONSTANT20) {
      act();
    } else {
      run(act);
    }
  }
  template <class Act> void run(const Act &act) const {
    const atoms::slot_lock guard(*static_cast<const char *>(place));
    act();
  }
};

/// Whether two owners own the same object and point to the same place.
template <class Owner>
HEADSTART_CONSTEXPR20 bool same_owner(const Owner &a, const Owner &b) noexcept {
  return a.owner_equal(b) && share_access::object(a) == share_access::object(b);
}

/// Takes an argument over, so that the caller ends an empty one. clang 11 ends
/// it in a constant as it was handed over, so there it stays as it is.
template <class Owner>
HEADSTART_CONSTEXPR20 Owner take_over(Owner &given) noexcept {
#if HEADSTART_CLANG_11
  if (HEADSTART_IN_CONSTANT20) {
    return given;
  }
#endif
  return static_cast<Owner &&>(given);
}

// What was there before always ends outside of the lock, and so does a new
// owner that isn't needed. Each may be the last one of its object, and the
// destructor of that may come back to the lock.

template <class Owner, class Guarded>
HEADSTART_CONSTEXPR20 Owner load_owner(const Owner &place,
                                       const Guarded &guarded) noexcept {
  Owner result;
  guarded([&] { result = place; });
  return result;
}
template <class Owner, class Guarded>
HEADSTART_CONSTEXPR20 Owner exchange_owner(Owner &place, Owner &next,
                                           const Guarded &guarded) noexcept {
  Owner result(detail::take_over(next));
  guarded([&] { place.swap(result); });
  return result;
}
template <class Owner, class Guarded>
HEADSTART_CONSTEXPR20 bool
compare_exchange_owner(Owner &place, Owner &expected, Owner &next,
                       const Guarded &guarded) noexcept {
  Owner other(detail::take_over(next));
  Owner found;
  bool as_expected = false;
  guarded([&] {
    as_expected = detail::same_owner(place, expected);
    if (as_expected) {
      place.swap(other);
    } else {
      found = place;
    }
  });
  if (!as_expected) {
    expected.swap(found);
  }
  return as_expected;
}

/// What an atomic of either owner can do. The orders are only there to be the
/// same as elsewhere: a lock keeps the strictest one.
template <class Owner> class atomic_owner {
  using order = memory_order;

public:
  using value_type = Owner;
  static constexpr bool is_always_lock_free = false;

  constexpr atomic_owner() noexcept = default;
  HEADSTART_CONSTEXPR20 atomic_owner(Owner first) noexcept
      : value_(detail::take_over(first)) {}
  atomic_owner(const atomic_owner &) = delete;
  atomic_owner &operator=(const atomic_owner &) = delete;
  HEADSTART_CONSTEXPR20 void operator=(Owner desired) noexcept {
    static_cast<void>(exchange(detail::take_over(desired)));
  }
  HEADSTART_CONSTEXPR20 operator Owner() const noexcept { return load(); }

  [[nodiscard]] constexpr bool is_lock_free() const noexcept { return false; }
  [[nodiscard]] HEADSTART_CONSTEXPR20 Owner
  load(order /*how*/ = order::seq_cst) const noexcept {
    return detail::load_owner(value_, under_lock{lock_});
  }
  HEADSTART_CONSTEXPR20 void store(Owner desired,
                                   order /*how*/ = order::seq_cst) noexcept {
    static_cast<void>(exchange(detail::take_over(desired)));
  }
  HEADSTART_CONSTEXPR20 Owner
  exchange(Owner desired, order /*how*/ = order::seq_cst) noexcept {
    return detail::exchange_owner(value_, desired, under_lock{lock_});
  }
  /// Writes `desired` if `expected` is there. If not, `expected` becomes what
  /// is there.
  HEADSTART_CONSTEXPR20 bool
  compare_exchange_strong(Owner &expected, Owner desired,
                          order /*how*/ = order::seq_cst,
                          order /*how_else*/ = order::seq_cst) noexcept {
    return detail::compare_exchange_owner(value_, expected, desired,
                                          under_lock{lock_});
  }
  HEADSTART_CONSTEXPR20 bool
  compare_exchange_weak(Owner &expected, Owner desired,
                        order /*how*/ = order::seq_cst,
                        order /*how_else*/ = order::seq_cst) noexcept {
    return compare_exchange_strong(expected, detail::take_over(desired));
  }

  /// Sleeps while this one is there. Somebody has to call notify_one() or
  /// notify_all() after a change.
  HEADSTART_CONSTEXPR20 void
  wait(const Owner &old, order /*how*/ = order::seq_cst) const noexcept {
    while (true) {
      const unsigned seen = atoms::load(changes_, order::acquire);
      if (!detail::same_owner(load(), old)) {
        return;
      }
      atoms::wait(changes_, seen, order::acquire);
    }
  }
  constexpr void notify_one() noexcept { tell(false); }
  constexpr void notify_all() noexcept { tell(true); }

private:
  constexpr void tell(bool everybody) noexcept {
    atoms::fetch<atoms::change::plus>(changes_, 1U, order::release);
    atoms::notify(changes_, everybody);
  }

  mutable lock_word lock_;
  unsigned changes_ = 0;
  Owner value_;
};
} // namespace detail

/// A shared_ptr that several threads may read and change at the same time.
template <class T>
struct atomic<shared_ptr<T>> : detail::atomic_owner<shared_ptr<T>> {
  constexpr atomic() noexcept = default;
  constexpr atomic(nullptr_t) noexcept {}
  using detail::atomic_owner<shared_ptr<T>>::atomic_owner;
  using detail::atomic_owner<shared_ptr<T>>::operator=;
  HEADSTART_CONSTEXPR20 void operator=(nullptr_t) noexcept {
    this->store(nullptr);
  }
};
template <class T>
struct atomic<weak_ptr<T>> : detail::atomic_owner<weak_ptr<T>> {
  using detail::atomic_owner<weak_ptr<T>>::atomic_owner;
  using detail::atomic_owner<weak_ptr<T>>::operator=;
};

// The same for a shared_ptr that is no atomic. It works if all threads use it
// only like this. An atomic<shared_ptr<T>> makes sure of that.

template <class T>
[[nodiscard]] constexpr bool
atomic_is_lock_free(const shared_ptr<T> * /*place*/) noexcept {
  return false;
}
template <class T>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
atomic_load(const shared_ptr<T> *place) noexcept {
  return detail::load_owner(*place, detail::under_slot{place});
}
template <class T>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
atomic_load_explicit(const shared_ptr<T> *place,
                     memory_order /*how*/) noexcept {
  return headstart::atomic_load(place);
}
template <class T>
HEADSTART_CONSTEXPR20 shared_ptr<T>
atomic_exchange(shared_ptr<T> *place,
                type_identity_t<shared_ptr<T>> desired) noexcept {
  return detail::exchange_owner(*place, desired, detail::under_slot{place});
}
template <class T>
HEADSTART_CONSTEXPR20 shared_ptr<T>
atomic_exchange_explicit(shared_ptr<T> *place,
                         type_identity_t<shared_ptr<T>> desired,
                         memory_order /*how*/) noexcept {
  return detail::exchange_owner(*place, desired, detail::under_slot{place});
}
template <class T>
HEADSTART_CONSTEXPR20 void
atomic_store(shared_ptr<T> *place,
             type_identity_t<shared_ptr<T>> desired) noexcept {
  static_cast<void>(
      detail::exchange_owner(*place, desired, detail::under_slot{place}));
}
template <class T>
HEADSTART_CONSTEXPR20 void
atomic_store_explicit(shared_ptr<T> *place,
                      type_identity_t<shared_ptr<T>> desired,
                      memory_order /*how*/) noexcept {
  static_cast<void>(
      detail::exchange_owner(*place, desired, detail::under_slot{place}));
}
template <class T>
HEADSTART_CONSTEXPR20 bool atomic_compare_exchange_strong(
    shared_ptr<T> *place, type_identity_t<shared_ptr<T>> *expected,
    type_identity_t<shared_ptr<T>> desired) noexcept {
  return detail::compare_exchange_owner(*place, *expected, desired,
                                        detail::under_slot{place});
}
template <class T>
HEADSTART_CONSTEXPR20 bool
atomic_compare_exchange_weak(shared_ptr<T> *place,
                             type_identity_t<shared_ptr<T>> *expected,
                             type_identity_t<shared_ptr<T>> desired) noexcept {
  return detail::compare_exchange_owner(*place, *expected, desired,
                                        detail::under_slot{place});
}
template <class T>
HEADSTART_CONSTEXPR20 bool atomic_compare_exchange_strong_explicit(
    shared_ptr<T> *place, type_identity_t<shared_ptr<T>> *expected,
    type_identity_t<shared_ptr<T>> desired, memory_order /*how*/,
    memory_order /*how_else*/) noexcept {
  return detail::compare_exchange_owner(*place, *expected, desired,
                                        detail::under_slot{place});
}
template <class T>
HEADSTART_CONSTEXPR20 bool atomic_compare_exchange_weak_explicit(
    shared_ptr<T> *place, type_identity_t<shared_ptr<T>> *expected,
    type_identity_t<shared_ptr<T>> desired, memory_order /*how*/,
    memory_order /*how_else*/) noexcept {
  return detail::compare_exchange_owner(*place, *expected, desired,
                                        detail::under_slot{place});
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
