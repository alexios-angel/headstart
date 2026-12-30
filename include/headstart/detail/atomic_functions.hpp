#ifndef HEADSTART_DETAIL_ATOMIC_FUNCTIONS_HPP
#define HEADSTART_DETAIL_ATOMIC_FUNCTIONS_HPP

#include "atomic_operations.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The members of atomic as functions, which look the same in C.
///
/// In the standard each is there for `atomic<T> *` and for a volatile one. Here
/// A stands for both. T is only for a call that names it, such as
/// atomic_load<int>(&number).

namespace headstart {
inline namespace HEADSTART_ABI {

template <class T> struct atomic;

namespace detail {
template <class T> T inside_of(const volatile atomic<T> *);
/// The type inside of an atomic. For everything else there is none, and then a
/// function with it doesn't take part.
template <class A>
using inside = decltype(detail::inside_of(static_cast<A *>(nullptr)));
} // namespace detail

/// Whether no operation needs a lock.
template <class T = void, class A>
constexpr enable_if_t<sizeof(detail::inside<A>) != 0, bool>
atomic_is_lock_free(A *a) noexcept {
  return a->is_lock_free();
}
/// Gives an atomic its first value, before other threads know it.
template <class T = void, class A>
constexpr void_t<detail::inside<A>>
atomic_init(A *a, detail::inside<A> value) noexcept {
  a->store(value, memory_order::relaxed);
}
/// Writes the value.
template <class T = void, class A>
constexpr void_t<detail::inside<A>>
atomic_store(A *a, detail::inside<A> desired) noexcept {
  a->store(desired);
}
template <class T = void, class A>
constexpr void_t<detail::inside<A>>
atomic_store_explicit(A *a, detail::inside<A> desired,
                      memory_order how) noexcept {
  a->store(desired, how);
}
/// Reads the value.
template <class T = void, class A>
constexpr detail::inside<A> atomic_load(A *a) noexcept {
  return a->load();
}
template <class T = void, class A>
constexpr detail::inside<A> atomic_load_explicit(A *a,
                                                 memory_order how) noexcept {
  return a->load(how);
}
/// Writes a value and gives the one before.
template <class T = void, class A>
constexpr detail::inside<A>
atomic_exchange(A *a, detail::inside<A> desired) noexcept {
  return a->exchange(desired);
}
template <class T = void, class A>
constexpr detail::inside<A>
atomic_exchange_explicit(A *a, detail::inside<A> desired,
                         memory_order how) noexcept {
  return a->exchange(desired, how);
}
/// Writes a value if the one before is the expected one. If not, it puts that
/// one into `*expected` and says false. The weak one may do so for no reason.
template <class T = void, class A>
constexpr enable_if_t<sizeof(detail::inside<A>) != 0, bool>
atomic_compare_exchange_weak(A *a, detail::inside<A> *expected,
                             detail::inside<A> desired) noexcept {
  return a->compare_exchange_weak(*expected, desired);
}
template <class T = void, class A>
constexpr enable_if_t<sizeof(detail::inside<A>) != 0, bool>
atomic_compare_exchange_weak_explicit(A *a, detail::inside<A> *expected,
                                      detail::inside<A> desired,
                                      memory_order success,
                                      memory_order failure) noexcept {
  return a->compare_exchange_weak(*expected, desired, success, failure);
}
template <class T = void, class A>
constexpr enable_if_t<sizeof(detail::inside<A>) != 0, bool>
atomic_compare_exchange_strong(A *a, detail::inside<A> *expected,
                               detail::inside<A> desired) noexcept {
  return a->compare_exchange_strong(*expected, desired);
}
template <class T = void, class A>
constexpr enable_if_t<sizeof(detail::inside<A>) != 0, bool>
atomic_compare_exchange_strong_explicit(A *a, detail::inside<A> *expected,
                                        detail::inside<A> desired,
                                        memory_order success,
                                        memory_order failure) noexcept {
  return a->compare_exchange_strong(*expected, desired, success, failure);
}
/// Changes the value and gives the one before.
template <class T = void, class A>
constexpr detail::inside<A>
atomic_fetch_add(A *a, typename A::difference_type with) noexcept {
  return a->fetch_add(with);
}
template <class T = void, class A>
constexpr detail::inside<A>
atomic_fetch_add_explicit(A *a, typename A::difference_type with,
                          memory_order how) noexcept {
  return a->fetch_add(with, how);
}
template <class T = void, class A>
constexpr detail::inside<A>
atomic_fetch_sub(A *a, typename A::difference_type with) noexcept {
  return a->fetch_sub(with);
}
template <class T = void, class A>
constexpr detail::inside<A>
atomic_fetch_sub_explicit(A *a, typename A::difference_type with,
                          memory_order how) noexcept {
  return a->fetch_sub(with, how);
}
template <class T = void, class A>
constexpr detail::inside<A> atomic_fetch_and(A *a,
                                             detail::inside<A> with) noexcept {
  return a->fetch_and(with);
}
template <class T = void, class A>
constexpr detail::inside<A>
atomic_fetch_and_explicit(A *a, detail::inside<A> with,
                          memory_order how) noexcept {
  return a->fetch_and(with, how);
}
template <class T = void, class A>
constexpr detail::inside<A> atomic_fetch_or(A *a,
                                            detail::inside<A> with) noexcept {
  return a->fetch_or(with);
}
template <class T = void, class A>
constexpr detail::inside<A>
atomic_fetch_or_explicit(A *a, detail::inside<A> with,
                         memory_order how) noexcept {
  return a->fetch_or(with, how);
}
template <class T = void, class A>
constexpr detail::inside<A> atomic_fetch_xor(A *a,
                                             detail::inside<A> with) noexcept {
  return a->fetch_xor(with);
}
template <class T = void, class A>
constexpr detail::inside<A>
atomic_fetch_xor_explicit(A *a, detail::inside<A> with,
                          memory_order how) noexcept {
  return a->fetch_xor(with, how);
}
/// Sleeps until there is another value than `old`, and somebody says so.
template <class T = void, class A>
constexpr void_t<detail::inside<A>>
atomic_wait(A *a, detail::inside<A> old) noexcept {
  a->wait(old);
}
template <class T = void, class A>
constexpr void_t<detail::inside<A>>
atomic_wait_explicit(A *a, detail::inside<A> old, memory_order how) noexcept {
  a->wait(old, how);
}
/// Says that there is another value, to one thread that waits or to all.
template <class T = void, class A>
constexpr void_t<detail::inside<A>> atomic_notify_one(A *a) noexcept {
  a->notify_one();
}
template <class T = void, class A>
constexpr void_t<detail::inside<A>> atomic_notify_all(A *a) noexcept {
  a->notify_all();
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
