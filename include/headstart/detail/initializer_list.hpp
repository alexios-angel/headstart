#ifndef HEADSTART_DETAIL_INITIALIZER_LIST_HPP
#define HEADSTART_DETAIL_INITIALIZER_LIST_HPP

/// \file
/// The type of `{1, 2, 3}`. Compilers look for it in std and fill its two
/// members themselves, so a program without any C++ library gets it from here.

#if __has_include(<initializer_list>)
#include <initializer_list>
#else

namespace std {
template <class T> class initializer_list {
public:
  using value_type = T;
  using reference = const T &;
  using const_reference = const T &;
  using size_type = decltype(sizeof(0));
  using iterator = const T *;
  using const_iterator = const T *;

  constexpr initializer_list() noexcept = default;

  [[nodiscard]] constexpr size_type size() const noexcept { return size_; }
  [[nodiscard]] constexpr const T *begin() const noexcept { return first_; }
  [[nodiscard]] constexpr const T *end() const noexcept {
    return first_ + size_;
  }

private:
  // GCC calls this one.
  constexpr initializer_list(const T *first, size_type size) noexcept
      : first_(first), size_(size) {}

  const T *first_ = nullptr;
  size_type size_ = 0;
};
} // namespace std

#endif
#endif
