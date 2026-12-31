#ifndef HEADSTART_DETAIL_EXCEPTION_PTR_HPP
#define HEADSTART_DETAIL_EXCEPTION_PTR_HPP

#include "c_library.hpp"
#include "exception.hpp"

// The runtime of the compiler keeps the exceptions of each thread. It is a part
// of the C++ library, so a program without one has no exception_ptr.
#if __has_include(<__config>)
#define HEADSTART_EXCEPTION_PTR 1 // libc++
#elif __has_include(<bits/c++config.h>)
#define HEADSTART_EXCEPTION_PTR 2 // libstdc++
#elif __has_include(<yvals_core.h>)
#define HEADSTART_EXCEPTION_PTR 3 // Microsoft's, where <new> has all of it
#include <new>
#else
#define HEADSTART_EXCEPTION_PTR 0
#endif

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Keeps an exception after the handler that has caught it, for another place
/// or another thread.

#if HEADSTART_EXCEPTION_PTR
namespace headstart {
inline namespace HEADSTART_ABI {

/// What terminate() calls.
using terminate_handler = void (*)();

// What each runtime can do with an exception_ptr, of which it knows the bytes:
// make one for what this thread has caught last, copy it, end it, throw it.
namespace detail::runtime {
#if HEADSTART_EXCEPTION_PTR != 3
// They are called by the names that the linker knows. Their headers would take
// longer to read than this whole one.
int count_uncaught() noexcept HEADSTART_FROM_C(_ZSt19uncaught_exceptionsv);
terminate_handler get_handler() noexcept HEADSTART_FROM_C(_ZSt13get_terminatev);
terminate_handler set_handler(terminate_handler) noexcept
    HEADSTART_FROM_C(_ZSt13set_terminatePFvvE);
#endif

#if HEADSTART_EXCEPTION_PTR == 1
void *last_caught() noexcept HEADSTART_FROM_C(__cxa_current_primary_exception);
void add_owner(void *) noexcept
    HEADSTART_FROM_C(__cxa_increment_exception_refcount);
void remove_owner(void *) noexcept
    HEADSTART_FROM_C(__cxa_decrement_exception_refcount);
#ifdef __APPLE__
// Apple keeps the function that throws again to itself. That of std takes an
// exception_ptr, which is the address of a pointer to the linker.
[[noreturn]] void raise(void *const *)
    HEADSTART_FROM_C(_ZSt17rethrow_exceptionSt13exception_ptr);
#else
void raise(void *) HEADSTART_FROM_C(__cxa_rethrow_primary_exception);
#endif

inline void make(void **to) noexcept { *to = runtime::last_caught(); }
inline void copy(void **to, void *const *from) noexcept {
  *to = *from;
  runtime::add_owner(*to);
}
inline void end(void **what) noexcept { runtime::remove_owner(*what); }
[[noreturn]] inline void raise_again(void *const *what) {
#ifdef __APPLE__
  runtime::raise(what);
#else
  runtime::raise(*what);
  __builtin_unreachable();
#endif
}
#elif HEADSTART_EXCEPTION_PTR == 2
// Has a destructor as std's own class, so that both are passed in the same way.
struct handed_over {
  void *exception;
  ~handed_over() {} // NOLINT(modernize-use-equals-default)
};
handed_over last_caught() noexcept HEADSTART_FROM_C(_ZSt17current_exceptionv);
void copy(void **to, void *const *from) noexcept
    HEADSTART_FROM_C(_ZNSt15__exception_ptr13exception_ptrC1ERKS0_);
void end(void **what) noexcept
    HEADSTART_FROM_C(_ZNSt15__exception_ptr13exception_ptrD1Ev);
[[noreturn]] void raise(handed_over) HEADSTART_FROM_C(
    _ZSt17rethrow_exceptionNSt15__exception_ptr13exception_ptrE);

inline void make(void **to) noexcept { *to = runtime::last_caught().exception; }
[[noreturn]] inline void raise_again(void *const *what) {
  runtime::raise(handed_over{*what});
}
#else
inline int count_uncaught() noexcept { return ::std::uncaught_exceptions(); }
inline terminate_handler get_handler() noexcept {
  return ::std::get_terminate();
}
inline terminate_handler set_handler(terminate_handler handler) noexcept {
  return ::std::set_terminate(handler);
}
inline void make(void **to) noexcept { ::__ExceptionPtrCurrentException(to); }
inline void copy(void **to, void *const *from) noexcept {
  ::__ExceptionPtrCopy(to, from);
}
inline void end(void **what) noexcept { ::__ExceptionPtrDestroy(what); }
[[noreturn]] inline void raise_again(void *const *what) {
  ::__ExceptionPtrRethrow(what);
}
#endif

/// Whether this runs in a constant, where nothing can be thrown before C++26.
/// Since then the compiler would have to say what was caught there.
constexpr bool nothing_was_thrown() noexcept {
#ifdef __cpp_constexpr_exceptions
  return false;
#else
  return __builtin_is_constant_evaluated();
#endif
}

/// How many pointers an exception_ptr is.
inline constexpr int parts = HEADSTART_EXCEPTION_PTR == 3 ? 2 : 1;
} // namespace detail::runtime

// clang 11 works out what a `const` variable starts with as a constant. Nothing
// was thrown there, so it would never end the exception that the variable owns.
#if HEADSTART_CLANG_11
#define HEADSTART_CONSTEXPR_CAUGHT inline
#else
#define HEADSTART_CONSTEXPR_CAUGHT HEADSTART_CONSTEXPR20
#endif

class exception_ptr;
/// Throws the exception again. It has to be there.
[[noreturn]] inline void rethrow_exception(exception_ptr what);

/// Owns an exception together with all its other owners, or nothing. Handlers
/// of std and of Headstart see the same exceptions.
class exception_ptr {
public:
  constexpr exception_ptr() noexcept = default;
  constexpr exception_ptr(decltype(nullptr)) noexcept {}
  HEADSTART_CONSTEXPR20 exception_ptr(const exception_ptr &other) noexcept {
    if (other.part_[0] != nullptr) {
      detail::runtime::copy(part_, other.part_);
    }
  }
  constexpr exception_ptr(exception_ptr &&other) noexcept { trade(other); }
  HEADSTART_CONSTEXPR20 exception_ptr &operator=(exception_ptr other) noexcept {
    trade(other);
    return *this;
  }
  HEADSTART_CONSTEXPR20 ~exception_ptr() {
    if (part_[0] != nullptr) {
      detail::runtime::end(part_);
    }
  }

  constexpr explicit operator bool() const noexcept {
    return part_[0] != nullptr;
  }
  [[nodiscard]] friend constexpr bool
  operator==(const exception_ptr &a, const exception_ptr &b) noexcept {
    return a.part_[0] == b.part_[0];
  }
  [[nodiscard]] friend constexpr bool
  operator!=(const exception_ptr &a, const exception_ptr &b) noexcept {
    return !(a == b);
  }
  friend constexpr void swap(exception_ptr &a, exception_ptr &b) noexcept;
  friend HEADSTART_CONSTEXPR_CAUGHT exception_ptr current_exception() noexcept;
  friend void rethrow_exception(exception_ptr what);

private:
  constexpr void trade(exception_ptr &other) noexcept {
    for (int i = 0; i != detail::runtime::parts; ++i) {
      void *const mine = part_[i];
      part_[i] = other.part_[i];
      other.part_[i] = mine;
    }
  }

  void *part_[detail::runtime::parts] = {};
};

constexpr void swap(exception_ptr &a, exception_ptr &b) noexcept { a.trade(b); }
/// What the innermost handler of this thread has caught.
[[nodiscard]] HEADSTART_CONSTEXPR_CAUGHT exception_ptr
current_exception() noexcept {
  exception_ptr result;
  if (!detail::runtime::nothing_was_thrown()) {
    detail::runtime::make(result.part_);
  }
  return result;
}
[[noreturn]] inline void rethrow_exception(exception_ptr what) {
  if (!what) {
    headstart::terminate();
  }
  detail::runtime::raise_again(what.part_);
}
/// An exception_ptr for a copy of this object, as if it had been thrown.
template <class E>
[[nodiscard]] exception_ptr make_exception_ptr(E error) noexcept {
#if HEADSTART_EXCEPTIONS
  try {
    throw static_cast<E &&>(error);
  } catch (...) {
    return headstart::current_exception();
  }
#else
  static_cast<void>(error);
  return nullptr;
#endif
}

/// How many exceptions of this thread are on their way to a handler.
template <int = 0> [[nodiscard]] constexpr int uncaught_exceptions() noexcept {
  return detail::runtime::nothing_was_thrown()
             ? 0
             : detail::runtime::count_uncaught();
}
/// What terminate() calls now.
[[nodiscard]] inline terminate_handler get_terminate() noexcept {
  return detail::runtime::get_handler();
}
/// Has terminate() call something else, and returns what it was.
inline terminate_handler set_terminate(terminate_handler handler) noexcept {
  return detail::runtime::set_handler(handler);
}

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
