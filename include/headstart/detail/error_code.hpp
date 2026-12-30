#ifndef HEADSTART_DETAIL_ERROR_CODE_HPP
#define HEADSTART_DETAIL_ERROR_CODE_HPP

#include "../stdexcept.hpp"
#include "errc.hpp"
#include "error_text.hpp"
#include "relations.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The error that a system or a lock gives, and the exception that carries it.
/// Locks and threads throw it, and they shouldn't have to read strings for
/// that. So what needs a string or a category's object is only declared here,
/// and <system_error> has the rest.

namespace headstart {
inline namespace HEADSTART_ABI {

template <class Char> struct char_traits;
template <class T> class allocator;
template <class Char, class Traits, class Allocator> class basic_string;
class error_code;
class error_condition;

/// Specialise these for an enum of your own whose values are errors. Then they
/// turn into an error_code or an error_condition by themselves.
template <class T> struct is_error_code_enum : false_type {};
template <class T> struct is_error_condition_enum : false_type {};
template <> struct is_error_condition_enum<errc> : true_type {};
template <class T>
inline constexpr bool is_error_code_enum_v = is_error_code_enum<T>::value;
template <class T>
inline constexpr bool is_error_condition_enum_v =
    is_error_condition_enum<T>::value;

namespace detail {
class posix_category;
using plain_string = basic_string<char, char_traits<char>, allocator<char>>;
/// Here nothing is found but a function that is declared beside the enum. These
/// two hide all others. They fit no call, and nobody defines them.
namespace beside_the_enum {
void make_error_code();
void make_error_condition();
template <class Enum> constexpr auto code_of(Enum error) noexcept {
  return make_error_code(error);
}
template <class Enum> constexpr auto condition_of(Enum error) noexcept {
  return make_error_condition(error);
}
} // namespace beside_the_enum

/// An error of POSIX. It needs no object of a category.
struct known_error {
  errc code;
};
} // namespace detail

// GCC before version 13 finds a destructor in a constant only if it has a body.
// NOLINTBEGIN(modernize-use-equals-default)

/// Who gives the numbers of errors a meaning. Derive a class from it for
/// numbers of your own, and have one object of that class: two categories are
/// the same if they are one object.
class HEADSTART_ONE_PER_PROGRAM error_category {
public:
  constexpr error_category() noexcept = default;
  error_category(const error_category &) = delete;
  error_category &operator=(const error_category &) = delete;
  HEADSTART_CONSTEXPR20 virtual ~error_category() {}

  [[nodiscard]] HEADSTART_CONSTEXPR20 virtual const char *
  name() const noexcept = 0;
  /// What a number means, in words.
  [[nodiscard]] HEADSTART_CONSTEXPR20 virtual detail::plain_string
  message(int value) const = 0;
  /// What a program asks for when it means this number.
  [[nodiscard]] HEADSTART_CONSTEXPR20 virtual error_condition
  default_error_condition(int value) const noexcept;
  /// Whether a number of this category means what the condition asks for.
  [[nodiscard]] HEADSTART_CONSTEXPR20 virtual bool
  equivalent(int value, const error_condition &condition) const noexcept;
  /// Whether a condition of this category, by its number, asks for the code.
  [[nodiscard]] HEADSTART_CONSTEXPR20 virtual bool
  equivalent(const error_code &code, int value) const noexcept;

  [[nodiscard]] constexpr bool
  operator==(const error_category &other) const noexcept {
    return this == &other;
  }
  [[nodiscard]] constexpr bool
  operator!=(const error_category &other) const noexcept {
    return this != &other;
  }
  /// The order is that of their addresses, which no constant knows.
  [[nodiscard]] constexpr bool
  operator<(const error_category &other) const noexcept {
    return this < &other;
  }
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
  template <class None = int>
  [[nodiscard]] constexpr auto
  operator<=>(const error_category &other) const noexcept
      -> detail::known<std::strong_ordering, None> {
    return static_cast<const void *>(this) <=>
           static_cast<const typename detail::later<void, None>::type *>(
               &other);
  }
#endif

private:
  friend detail::posix_category;
  friend error_code;
  friend error_condition;
  constexpr explicit error_category(bool posix) noexcept : posix_(posix) {}
  /// How an error remembers its category: nullptr is that of POSIX.
  [[nodiscard]] constexpr const error_category *id() const noexcept {
    return posix_ ? nullptr : this;
  }

  bool posix_ = false;
};
// NOLINTEND(modernize-use-equals-default)

/// What a program asks an error_code for.
class error_condition {
public:
  constexpr error_condition() noexcept = default;
  constexpr error_condition(int value, const error_category &category) noexcept
      : value_(value), category_(category.id()) {}
  constexpr explicit error_condition(detail::known_error error) noexcept
      : value_(static_cast<int>(error.code)) {}
  /// The condition that make_error_condition() makes of a value.
  template <class Enum, enable_if_t<is_error_condition_enum_v<Enum>, int> = 0>
  constexpr error_condition(Enum error) noexcept
      : error_condition(detail::beside_the_enum::condition_of(error)) {}
  template <class Enum, enable_if_t<is_error_condition_enum_v<Enum>, int> = 0>
  constexpr error_condition &operator=(Enum error) noexcept {
    return *this = error_condition(error);
  }

  constexpr void assign(int value, const error_category &category) noexcept {
    *this = error_condition(value, category);
  }
  constexpr void clear() noexcept { *this = error_condition(); }

  [[nodiscard]] constexpr int value() const noexcept { return value_; }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const error_category &
  category() const noexcept;
  [[nodiscard]] HEADSTART_CONSTEXPR20 detail::plain_string message() const;
  constexpr explicit operator bool() const noexcept { return value_ != 0; }

  [[nodiscard]] friend constexpr bool
  operator==(const error_condition &a, const error_condition &b) noexcept {
    return a.value_ == b.value_ && a.category_ == b.category_;
  }
  [[nodiscard]] friend constexpr bool
  operator!=(const error_condition &a, const error_condition &b) noexcept {
    return !(a == b);
  }

private:
  friend error_code;
  int value_ = 0;
  const error_category *category_ = nullptr;
};

/// A number that says what went wrong, and who gave it a meaning.
class error_code {
public:
  /// All went well.
  HEADSTART_CONSTEXPR20 error_code() noexcept;
  constexpr error_code(int value, const error_category &category) noexcept
      : value_(value), category_(category.id()) {}
  constexpr explicit error_code(detail::known_error error) noexcept
      : value_(static_cast<int>(error.code)) {}
  /// The error that make_error_code() makes of a value.
  template <class Enum, enable_if_t<is_error_code_enum_v<Enum>, int> = 0>
  constexpr error_code(Enum error) noexcept
      : error_code(detail::beside_the_enum::code_of(error)) {}
  template <class Enum, enable_if_t<is_error_code_enum_v<Enum>, int> = 0>
  constexpr error_code &operator=(Enum error) noexcept {
    return *this = error_code(error);
  }

  constexpr void assign(int value, const error_category &category) noexcept {
    *this = error_code(value, category);
  }
  HEADSTART_CONSTEXPR20 void clear() noexcept;

  [[nodiscard]] constexpr int value() const noexcept { return value_; }
  /// Who gave the number its meaning.
  [[nodiscard]] HEADSTART_CONSTEXPR20 const error_category &
  category() const noexcept;
  /// The same error in the numbers of POSIX, if there is one.
  [[nodiscard]] HEADSTART_CONSTEXPR20 error_condition
  default_error_condition() const noexcept;
  /// What it means, in words.
  [[nodiscard]] HEADSTART_CONSTEXPR20 detail::plain_string message() const;
  /// Whether something went wrong.
  constexpr explicit operator bool() const noexcept { return value_ != 0; }

  [[nodiscard]] friend constexpr bool operator==(const error_code &a,
                                                 const error_code &b) noexcept {
    return a.value_ == b.value_ && a.category_ == b.category_;
  }
  [[nodiscard]] friend constexpr bool operator!=(const error_code &a,
                                                 const error_code &b) noexcept {
    return !(a == b);
  }
  /// Whether the condition asks for this code.
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 bool
  operator==(const error_code &code,
             const error_condition &condition) noexcept {
    return code.means(condition);
  }
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 bool
  operator==(const error_condition &condition,
             const error_code &code) noexcept {
    return code.means(condition);
  }
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 bool
  operator!=(const error_code &code,
             const error_condition &condition) noexcept {
    return !code.means(condition);
  }
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 bool
  operator!=(const error_condition &condition,
             const error_code &code) noexcept {
    return !code.means(condition);
  }

private:
  /// Both categories may say so. That of POSIX has nothing to say to others.
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool
  means(const error_condition &condition) const noexcept {
    const error_category *const other = condition.category_;
    if (category_ == nullptr && other == nullptr) {
      return value_ == condition.value_;
    }
    return (category_ != nullptr && category_->equivalent(value_, condition)) ||
           (other != nullptr && other->equivalent(*this, condition.value_));
  }

  int value_ = 0;
  const error_category *category_ = nullptr;
};

[[nodiscard]] constexpr error_code make_error_code(errc error) noexcept {
  return error_code(detail::known_error{error});
}
[[nodiscard]] constexpr error_condition
make_error_condition(errc error) noexcept {
  return error_condition(detail::known_error{error});
}

HEADSTART_CONSTEXPR20 error_condition
error_category::default_error_condition(int value) const noexcept {
  return {value, *this};
}
HEADSTART_CONSTEXPR20 bool
error_category::equivalent(int value,
                           const error_condition &condition) const noexcept {
  return default_error_condition(value) == condition;
}
HEADSTART_CONSTEXPR20 bool
error_category::equivalent(const error_code &code, int value) const noexcept {
  return code == error_code(value, *this);
}

// GCC before version 13 finds a destructor in a constant only if it has a body.
// NOLINTBEGIN(modernize-use-equals-default)

/// An exception with an error_code.
class HEADSTART_ONE_PER_PROGRAM system_error : public runtime_error {
public:
  HEADSTART_CONSTEXPR20 ~system_error() override {}
  explicit HEADSTART_CONSTEXPR20 system_error(detail::known_error error)
      : runtime_error(detail::error_text(static_cast<int>(error.code))),
        code_(error) {}
  explicit HEADSTART_CONSTEXPR20 system_error(error_code code);
  HEADSTART_CONSTEXPR20 system_error(error_code code, const char *text);
  HEADSTART_CONSTEXPR20 system_error(error_code code,
                                     const detail::plain_string &text);
  HEADSTART_CONSTEXPR20 system_error(int value, const error_category &category);
  HEADSTART_CONSTEXPR20 system_error(int value, const error_category &category,
                                     const char *text);
  HEADSTART_CONSTEXPR20 system_error(int value, const error_category &category,
                                     const detail::plain_string &text);

  [[nodiscard]] constexpr const error_code &code() const noexcept {
    return code_;
  }

private:
  error_code code_;
};
// NOLINTEND(modernize-use-equals-default)

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
