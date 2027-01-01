#ifndef HEADSTART_DETAIL_STDEXCEPT_HPP
#define HEADSTART_DETAIL_STDEXCEPT_HPP

#include "count.hpp"
#include "exception.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Exceptions with a message, as in <stdexcept>.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// A text that all copies share, because an exception must not throw while it
/// is copied.
class shared_text {
public:
  explicit HEADSTART_CONSTEXPR20 shared_text(const char *text)
      : block_(new block) {
    size_t size = 0;
    while (text[size] != '\0') {
      ++size;
    }
    block_->text = new char[size + 1];
    for (size_t i = 0; i <= size; ++i) {
      block_->text[i] = text[i];
    }
  }
  HEADSTART_CONSTEXPR20 shared_text(const shared_text &other) noexcept
      : block_(other.block_) {
    detail::count_up(block_->users);
  }
  HEADSTART_CONSTEXPR20 shared_text &
  operator=(const shared_text &other) noexcept {
    if (this != &other) {
      detail::count_up(other.block_->users);
      leave();
      block_ = other.block_;
    }
    return *this;
  }
  HEADSTART_CONSTEXPR20 ~shared_text() { leave(); }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *get() const noexcept {
    return block_->text;
  }

private:
  struct block {
    char *text = nullptr;
    int users = 1;
  };
  HEADSTART_CONSTEXPR20 void leave() noexcept {
    if (detail::count_down(block_->users) == 0) {
      delete[] block_->text;
      delete block_;
    }
  }
  block *block_;
};

/// Anything that has a c_str(), such as a string of Headstart or of std.
template <class T>
using c_string_of = enable_if_t<
    is_convertible_v<decltype(declval<const T &>().c_str()), const char *>,
    int>;
} // namespace detail

// GCC before version 13 finds a destructor in a constant only if it has a body.
// NOLINTBEGIN(modernize-use-equals-default)

/// A mistake of the programmer.
class HEADSTART_ONE_PER_PROGRAM logic_error : public exception {
public:
  HEADSTART_CONSTEXPR20 ~logic_error() override {}
  explicit HEADSTART_CONSTEXPR20 logic_error(const char *text) : text_(text) {}
  template <class String, detail::c_string_of<String> = 0>
  explicit HEADSTART_CONSTEXPR20 logic_error(const String &text)
      : text_(text.c_str()) {}
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *
  what() const noexcept override {
    // Visual Studio needs both casts to find text_ in a constant.
    return static_cast<const logic_error &>(
               static_cast<const exception &>(*this))
        .text_.get();
  }

private:
  detail::shared_text text_;
};
/// Something that can only go wrong while the program runs.
class HEADSTART_ONE_PER_PROGRAM runtime_error : public exception {
public:
  HEADSTART_CONSTEXPR20 ~runtime_error() override {}
  explicit HEADSTART_CONSTEXPR20 runtime_error(const char *text)
      : text_(text) {}
  template <class String, detail::c_string_of<String> = 0>
  explicit HEADSTART_CONSTEXPR20 runtime_error(const String &text)
      : text_(text.c_str()) {}
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *
  what() const noexcept override {
    // Visual Studio needs both casts to find text_ in a constant.
    return static_cast<const runtime_error &>(
               static_cast<const exception &>(*this))
        .text_.get();
  }

private:
  detail::shared_text text_;
};

class HEADSTART_ONE_PER_PROGRAM domain_error : public logic_error {
public:
  using logic_error::logic_error;
  HEADSTART_CONSTEXPR20 ~domain_error() override {}
};
class HEADSTART_ONE_PER_PROGRAM invalid_argument : public logic_error {
public:
  using logic_error::logic_error;
  HEADSTART_CONSTEXPR20 ~invalid_argument() override {}
};
class HEADSTART_ONE_PER_PROGRAM length_error : public logic_error {
public:
  using logic_error::logic_error;
  HEADSTART_CONSTEXPR20 ~length_error() override {}
};
class HEADSTART_ONE_PER_PROGRAM out_of_range : public logic_error {
public:
  using logic_error::logic_error;
  HEADSTART_CONSTEXPR20 ~out_of_range() override {}
};
class HEADSTART_ONE_PER_PROGRAM range_error : public runtime_error {
public:
  using runtime_error::runtime_error;
  HEADSTART_CONSTEXPR20 ~range_error() override {}
};
class HEADSTART_ONE_PER_PROGRAM overflow_error : public runtime_error {
public:
  using runtime_error::runtime_error;
  HEADSTART_CONSTEXPR20 ~overflow_error() override {}
};
class HEADSTART_ONE_PER_PROGRAM underflow_error : public runtime_error {
public:
  using runtime_error::runtime_error;
  HEADSTART_CONSTEXPR20 ~underflow_error() override {}
};
// NOLINTEND(modernize-use-equals-default)

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
