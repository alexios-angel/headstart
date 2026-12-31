#ifndef HEADSTART_ARCH_MSVC_HPP
#define HEADSTART_ARCH_MSVC_HPP

#include "../detail/core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Every processor of Visual Studio: x86, x86-64 and ARM. GCC and clang have
/// builtins for numbers that several threads use. Visual Studio has functions
/// instead, one for each size. Here the builtins are made of them, by the same
/// names, so the rest of the library needs its atomics only once.

#if HEADSTART_MSVC

#if defined(_M_IX86) || (defined(_M_X64) && !defined(_M_ARM64EC))
#define HEADSTART_X86 1
#else
#define HEADSTART_X86 0
#endif

// <intrin.h> has them, too, but it is several times as large as this library.
#define HEADSTART_DECLARE(size, type)                                          \
  extern "C" {                                                                 \
  type _InterlockedExchange##size(type volatile *, type);                      \
  type _InterlockedCompareExchange##size(type volatile *, type, type);         \
  type _InterlockedExchangeAdd##size(type volatile *, type);                   \
  type _InterlockedAnd##size(type volatile *, type);                           \
  type _InterlockedOr##size(type volatile *, type);                            \
  type _InterlockedXor##size(type volatile *, type);                           \
  }                                                                            \
  __pragma(intrinsic(_InterlockedExchange##size,                               \
                     _InterlockedCompareExchange##size,                        \
                     _InterlockedExchangeAdd##size, _InterlockedAnd##size,     \
                     _InterlockedOr##size, _InterlockedXor##size))
HEADSTART_DECLARE(8, char)
HEADSTART_DECLARE(16, short)
HEADSTART_DECLARE(, long)
#ifdef _WIN64
HEADSTART_DECLARE(64, long long)
#endif
#undef HEADSTART_DECLARE

extern "C" void _ReadWriteBarrier(void);
#pragma intrinsic(_ReadWriteBarrier)
#if HEADSTART_X86
extern "C" void _mm_pause(void);
#pragma intrinsic(_mm_pause)
#else
extern "C" void __dmb(unsigned);
extern "C" void __isb(unsigned);
#pragma intrinsic(__dmb, __isb)
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::arch {

inline void relax() noexcept {
#if HEADSTART_X86
  _mm_pause();
#else
  __isb(15); // as arm64.hpp does
#endif
}

/// The functions for a number of so many bytes. Each is a fence as well.
// ponytail: only the strictest order needs that on ARM. The functions there
// that end in _acq, _rel or _nf are for the others.
template <size_t> struct interlocked;
#define HEADSTART_INTERLOCKED(size, type)                                      \
  template <> struct interlocked<sizeof(type)> {                               \
    using number = type;                                                       \
    static type exchange(type volatile *at, type by) noexcept {                \
      return _InterlockedExchange##size(at, by);                               \
    }                                                                          \
    static type exchange_if(type volatile *at, type is, type by) noexcept {    \
      return _InterlockedCompareExchange##size(at, by, is);                    \
    }                                                                          \
    static type add(type volatile *at, type more) noexcept {                   \
      return _InterlockedExchangeAdd##size(at, more);                          \
    }                                                                          \
    static type bit_and(type volatile *at, type with) noexcept {               \
      return _InterlockedAnd##size(at, with);                                  \
    }                                                                          \
    static type bit_or(type volatile *at, type with) noexcept {                \
      return _InterlockedOr##size(at, with);                                   \
    }                                                                          \
    static type bit_xor(type volatile *at, type with) noexcept {               \
      return _InterlockedXor##size(at, with);                                  \
    }                                                                          \
  }
HEADSTART_INTERLOCKED(8, char);
HEADSTART_INTERLOCKED(16, short);
HEADSTART_INTERLOCKED(, long);
#ifdef _WIN64
HEADSTART_INTERLOCKED(64, long long);
#endif
#undef HEADSTART_INTERLOCKED

template <class T> using number_for = typename interlocked<sizeof(T)>::number;
/// An object as such a number. It may also be a pointer.
template <class T> volatile number_for<T> *number_at(volatile T *at) noexcept {
  return reinterpret_cast<volatile number_for<T> *>(at);
}

} // namespace detail::arch

// From here on, names, arguments and results are those of GCC.
#ifndef __ATOMIC_RELAXED
inline constexpr int __ATOMIC_RELAXED = 0;
inline constexpr int __ATOMIC_ACQUIRE = 2;
inline constexpr int __ATOMIC_RELEASE = 3;
inline constexpr int __ATOMIC_ACQ_REL = 4;
inline constexpr int __ATOMIC_SEQ_CST = 5;
#endif
#ifndef __BIGGEST_ALIGNMENT__
inline constexpr size_t __BIGGEST_ALIGNMENT__ = 16;
#endif
constexpr bool __atomic_always_lock_free(size_t size, const void *) noexcept {
  return size <= sizeof(void *) && (size & (size - 1)) == 0;
}

/// Keeps the compiler from moving reads and writes over this line.
inline void __atomic_signal_fence(int order) noexcept {
  if (order != __ATOMIC_RELAXED) {
#pragma warning(suppress : 4996) // <intrin.h> calls it outdated.
    _ReadWriteBarrier();
  }
}
/// Keeps the processor from it as well.
inline void __atomic_thread_fence(int order) noexcept {
  __atomic_signal_fence(order);
#if HEADSTART_X86
  // Such a processor only lets a read go before an earlier write. This stops
  // it.
  if (order == __ATOMIC_SEQ_CST) {
    long any = 0;
    _InterlockedExchangeAdd(&any, 0);
  }
#else
  if (order != __ATOMIC_RELAXED) {
    __dmb(11);
  }
#endif
}

template <class T>
T __atomic_exchange_n(volatile T *at, type_identity_t<T> value, int) noexcept {
  return (T)detail::arch::interlocked<sizeof(T)>::exchange(
      detail::arch::number_at(at), (detail::arch::number_for<T>)value);
}
template <class T>
bool __atomic_compare_exchange_n(volatile T *at, T *expected,
                                 type_identity_t<T> desired, bool /*weak*/,
                                 int /*success*/, int /*failure*/) noexcept {
  const T wanted = *expected;
  const T found = (T)detail::arch::interlocked<sizeof(T)>::exchange_if(
      detail::arch::number_at(at), (detail::arch::number_for<T>)wanted,
      (detail::arch::number_for<T>)desired);
  if (found == wanted) {
    return true;
  }
  *expected = found;
  return false;
}
template <class T> T __atomic_load_n(const volatile T *at, int order) noexcept {
  const T value = *at;
#if HEADSTART_X86
  __atomic_signal_fence(order);
#else
  __atomic_thread_fence(order);
#endif
  return value;
}
template <class T>
void __atomic_store_n(volatile T *at, type_identity_t<T> value,
                      int order) noexcept {
  if (order == __ATOMIC_SEQ_CST) {
    __atomic_exchange_n(at, value, order);
    return;
  }
#if HEADSTART_X86
  __atomic_signal_fence(order);
#else
  __atomic_thread_fence(order);
#endif
  *at = value;
}

// A pointer moves by bytes, not by objects.
#define HEADSTART_FETCH(name, act)                                             \
  template <class T, class With>                                               \
  T name(volatile T *at, With with, int) noexcept {                            \
    return (T)detail::arch::interlocked<sizeof(T)>::act(                       \
        detail::arch::number_at(at), (detail::arch::number_for<T>)with);       \
  }
HEADSTART_FETCH(__atomic_fetch_add, add)
HEADSTART_FETCH(__atomic_fetch_and, bit_and)
HEADSTART_FETCH(__atomic_fetch_or, bit_or)
HEADSTART_FETCH(__atomic_fetch_xor, bit_xor)
#undef HEADSTART_FETCH
template <class T, class With>
T __atomic_fetch_sub(volatile T *at, With with, int order) noexcept {
  return __atomic_fetch_add(at, 0 - with, order);
}
template <class T, class With>
T __atomic_add_fetch(volatile T *at, With with, int order) noexcept {
  return __atomic_fetch_add(at, with, order) + with;
}
template <class T, class With>
T __atomic_sub_fetch(volatile T *at, With with, int order) noexcept {
  return __atomic_fetch_sub(at, with, order) - with;
}

} // namespace HEADSTART_ABI
} // namespace headstart

#undef HEADSTART_X86
#endif

#endif
