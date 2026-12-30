#ifndef HEADSTART_SYSTEM_ERROR_HPP
#define HEADSTART_SYSTEM_ERROR_HPP

#include "detail/error_code.hpp"
#include "detail/hash.hpp"
#include "string.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Errors of the system, and of everybody who has numbers for them.
///
/// An error_code is the exact number that somebody gave. An error_condition is
/// what a program asks for, such as errc::timed_out, and it equals each code
/// that means the same.

namespace headstart {
inline namespace HEADSTART_ABI {

[[nodiscard]] HEADSTART_CONSTEXPR20 const error_category &
generic_category() noexcept;
[[nodiscard]] HEADSTART_CONSTEXPR20 const error_category &
system_category() noexcept;

// GCC before version 13 finds a destructor in a constant only if it has a body.
// NOLINTBEGIN(modernize-use-equals-default)

namespace detail {
/// The errors of POSIX, by the numbers that they have here.
class HEADSTART_ONE_PER_PROGRAM posix_category final : public error_category {
public:
  constexpr posix_category() noexcept : error_category(true) {}
  HEADSTART_CONSTEXPR20 ~posix_category() override {}
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *
  name() const noexcept override {
    return "generic";
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 string message(int value) const override {
    return detail::error_text(value);
  }
};
/// What the system itself gives. Linux and macOS have the numbers of POSIX, and
/// a few more.
class HEADSTART_ONE_PER_PROGRAM native_category final : public error_category {
public:
  constexpr native_category() noexcept = default;
  HEADSTART_CONSTEXPR20 ~native_category() override {}
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *
  name() const noexcept override {
    return "system";
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 string message(int value) const override {
    return detail::error_text(value);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 error_condition
  default_error_condition(int value) const noexcept override {
    if (string_view(detail::error_text(value)) == detail::unknown_error) {
      return {value, *this};
    }
    return {value, generic_category()};
  }
};
// NOLINTEND(modernize-use-equals-default)

/// An object that lives as long as the program, also for the destructors of
/// other global objects.
template <class T> union immortal {
  constexpr immortal() noexcept : value() {}
  HEADSTART_CONSTEXPR20 ~immortal() {}
  T value;
};
// Before C++20 clang still has each of them ended when the program ends, and
// that takes functions of a C++ library.
#if __has_cpp_attribute(clang::no_destroy)
#define HEADSTART_NEVER_ENDED [[clang::no_destroy]]
#else
#define HEADSTART_NEVER_ENDED
#endif
struct HEADSTART_ONE_PER_PROGRAM categories {
  HEADSTART_NEVER_ENDED static HEADSTART_CONSTEXPR20 const
      immortal<posix_category>
          posix{};
  HEADSTART_NEVER_ENDED static HEADSTART_CONSTEXPR20 const
      immortal<native_category>
          native{};
};
#undef HEADSTART_NEVER_ENDED
} // namespace detail

/// The category of POSIX's errors, whose names are in errc.
HEADSTART_CONSTEXPR20 const error_category &generic_category() noexcept {
  return detail::categories::posix.value;
}
/// The category of what the system says.
HEADSTART_CONSTEXPR20 const error_category &system_category() noexcept {
  return detail::categories::native.value;
}

HEADSTART_CONSTEXPR20 const error_category &
error_condition::category() const noexcept {
  return category_ == nullptr ? generic_category() : *category_;
}
HEADSTART_CONSTEXPR20 string error_condition::message() const {
  return category().message(value_);
}

HEADSTART_CONSTEXPR20 error_code::error_code() noexcept
    : category_(&system_category()) {}
HEADSTART_CONSTEXPR20 void error_code::clear() noexcept {
  *this = error_code();
}
HEADSTART_CONSTEXPR20 const error_category &
error_code::category() const noexcept {
  return category_ == nullptr ? generic_category() : *category_;
}
HEADSTART_CONSTEXPR20 error_condition
error_code::default_error_condition() const noexcept {
  return category().default_error_condition(value_);
}
HEADSTART_CONSTEXPR20 string error_code::message() const {
  return category().message(value_);
}

namespace detail {
/// -1, 0 or 1: errors are sorted by category, and then by number.
template <class Error>
constexpr int order_errors(const Error &a, const Error &b) noexcept {
  if (a.category() != b.category()) {
    return a.category() < b.category() ? -1 : 1;
  }
  return a.value() < b.value() ? -1 : a.value() > b.value() ? 1 : 0;
}
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
template <class Error>
using order_of_error = enable_if_t<is_same_v<Error, error_code> ||
                                       is_same_v<Error, error_condition>,
                                   detail::known<std::strong_ordering, Error>>;
#endif
} // namespace detail

[[nodiscard]] HEADSTART_CONSTEXPR20 bool
operator<(const error_code &a, const error_code &b) noexcept {
  return detail::order_errors(a, b) < 0;
}
[[nodiscard]] HEADSTART_CONSTEXPR20 bool
operator<(const error_condition &a, const error_condition &b) noexcept {
  return detail::order_errors(a, b) < 0;
}
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
template <class Error>
[[nodiscard]] constexpr auto operator<=>(const Error &a,
                                         const Error &b) noexcept
    -> detail::order_of_error<Error> {
  using order = detail::order_of_error<Error>;
  const int number = detail::order_errors(a, b);
  return number < 0 ? order::less : number > 0 ? order::greater : order::equal;
}
#endif

/// Writes an error_code such as "system:2" to a stream of any library.
template <class Stream>
auto operator<<(Stream &to, const error_code &code)
    -> decltype(to << "" << ':' << 1) {
  return to << code.category().name() << ':' << code.value();
}

// The texts of an exception: what the caller says, and what the number means.
HEADSTART_CONSTEXPR20 system_error::system_error(error_code code)
    : runtime_error(code.message()), code_(code) {}
HEADSTART_CONSTEXPR20 system_error::system_error(error_code code,
                                                 const char *text)
    : runtime_error(string(text) + ": " + code.message()), code_(code) {}
HEADSTART_CONSTEXPR20 system_error::system_error(error_code code,
                                                 const string &text)
    : runtime_error(text + ": " + code.message()), code_(code) {}
HEADSTART_CONSTEXPR20
system_error::system_error(int value, const error_category &category)
    : system_error(error_code(value, category)) {}
HEADSTART_CONSTEXPR20 system_error::system_error(int value,
                                                 const error_category &category,
                                                 const char *text)
    : system_error(error_code(value, category), text) {}
HEADSTART_CONSTEXPR20 system_error::system_error(int value,
                                                 const error_category &category,
                                                 const string &text)
    : system_error(error_code(value, category), text) {}

namespace detail {
struct hash_of_error {
  /// Not constexpr, because a part of it is the address of the category.
  template <class Error>
  [[nodiscard]] size_t operator()(const Error &error) const noexcept {
    return reinterpret_cast<size_t>(&error.category()) +
           static_cast<size_t>(error.value());
  }
};
} // namespace detail
template <> struct hash<error_code> : detail::hash_of_error {};
template <> struct hash<error_condition> : detail::hash_of_error {};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
