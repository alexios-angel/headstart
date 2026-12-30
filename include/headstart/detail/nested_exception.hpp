#ifndef HEADSTART_DETAIL_NESTED_EXCEPTION_HPP
#define HEADSTART_DETAIL_NESTED_EXCEPTION_HPP

#include "decay.hpp"
#include "exception_ptr.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Exceptions that carry the one that was caught when they were thrown.

#if HEADSTART_EXCEPTION_PTR
namespace headstart {
inline namespace HEADSTART_ABI {

/// A base class for an exception that says what it follows from.
class HEADSTART_ONE_PER_PROGRAM nested_exception {
public:
  HEADSTART_CONSTEXPR_CAUGHT nested_exception() noexcept
      : cause_(headstart::current_exception()) {}
  nested_exception(const nested_exception &) noexcept = default;
  nested_exception &operator=(const nested_exception &) noexcept = default;
  // GCC before version 13 finds a destructor in a constant only with a body.
  // NOLINTNEXTLINE(modernize-use-equals-default)
  HEADSTART_CONSTEXPR20 virtual ~nested_exception() {}

  /// Throws the exception that was caught when this one was made.
  [[noreturn]] void rethrow_nested() const {
    headstart::rethrow_exception(cause_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 exception_ptr
  nested_ptr() const noexcept {
    return cause_;
  }

private:
  exception_ptr cause_;
};

namespace detail {
template <class E>
struct HEADSTART_ONE_PER_PROGRAM with_cause : E, nested_exception {
  template <class From>
  explicit with_cause(From &&error) : E(static_cast<From &&>(error)) {}
};

/// Whether a cause can be added to an exception of this type.
template <class E>
inline constexpr bool takes_cause =
    __is_class(E) && !__is_final(E) && !__is_base_of(nested_exception, E);
} // namespace detail

/// Throws an error that also carries the exception that is being handled.
template <class E> [[noreturn]] void throw_with_nested(E &&error) {
#if HEADSTART_EXCEPTIONS
  if constexpr (detail::takes_cause<decay_t<E>>) {
    throw detail::with_cause<decay_t<E>>(static_cast<E &&>(error));
  } else {
    throw static_cast<E &&>(error);
  }
#else
  static_cast<void>(error);
  headstart::terminate();
#endif
}
/// Throws the exception that this one carries, if it carries one.
template <class E>
constexpr void rethrow_if_nested([[maybe_unused]] const E &error) {
  constexpr bool is_one = is_convertible_v<const E *, const nested_exception *>;
#ifdef __cpp_rtti
  // An object of a class that says nothing about it can still be one. Several
  // of them in one object could each be meant, so then nothing happens.
  constexpr bool may_be_one =
      __is_polymorphic(E) && (is_one || !__is_base_of(nested_exception, E));
#else
  constexpr bool may_be_one = is_one;
#endif
  if constexpr (may_be_one) {
    const auto *const nested =
        dynamic_cast<const nested_exception *>(__builtin_addressof(error));
    if (nested != nullptr) {
      nested->rethrow_nested();
    }
  }
}

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
