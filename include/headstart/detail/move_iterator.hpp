#ifndef HEADSTART_DETAIL_MOVE_ITERATOR_HPP
#define HEADSTART_DETAIL_MOVE_ITERATOR_HPP

#include "concepts.hpp"
#include "inner_iterator.hpp"
#include "iter_move.hpp"
#include "iterator_concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// An iterator whose elements are moved instead of copied.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
#if HEADSTART_CONCEPTS
/// What an iterator can do by the concepts. Its tags may say less.
template <class It> constexpr level find_concept_level() {
  if constexpr (random_access_iterator<It>) {
    return level::random_access;
  } else if constexpr (bidirectional_iterator<It>) {
    return level::bidirectional;
  } else {
    return forward_iterator<It> ? level::forward : level::input;
  }
}
#else
template <class It>
using moved_reference = conditional_t<
    is_reference_v<typename iterator_traits<It>::reference>,
    remove_reference_t<typename iterator_traits<It>::reference> &&,
    typename iterator_traits<It>::reference>;
#endif
} // namespace detail

/// Goes through the same elements as another iterator, and gives each of them
/// as a temporary, so that whoever reads one takes its value away.
template <class It> class move_iterator : public detail::category_of_inner<It> {
public:
  using iterator_type = It;
#if HEADSTART_CONCEPTS
  using iterator_concept = detail::std_tag<detail::find_concept_level<It>()>;
#endif
  using value_type = detail::inner_value<It>;
  using difference_type = detail::inner_difference<It>;
  using pointer = It;
  using reference = detail::moved_reference<It>;

  constexpr move_iterator()
#if HEADSTART_CONCEPTS
    requires default_initializable<It>
#endif
      : current_() {
  }
  constexpr explicit move_iterator(It it) : current_(static_cast<It &&>(it)) {}
  template <class Other, enable_if_t<!is_same_v<Other, It> &&
                                         is_convertible_v<const Other &, It>,
                                     int> = 0>
  constexpr move_iterator(const move_iterator<Other> &other)
      : current_(other.base()) {}
  template <class Other,
            bool Yes = !is_same_v<Other, It> &&
                       is_convertible_v<const Other &, It> &&
                       __is_assignable(It &, const Other &),
            enable_if_t<Yes, int> = 0>
  constexpr move_iterator &operator=(const move_iterator<Other> &other) {
    current_ = other.base();
    return *this;
  }

  [[nodiscard]] constexpr const It &base() const & noexcept { return current_; }
  [[nodiscard]] constexpr It base() && { return static_cast<It &&>(current_); }
  [[nodiscard]] constexpr reference operator*() const {
#if HEADSTART_CONCEPTS
    return ranges::iter_move(current_);
#else
    return static_cast<reference>(*current_);
#endif
  }
  [[nodiscard]] constexpr pointer operator->() const { return current_; }
  [[nodiscard]] constexpr reference operator[](difference_type n) const {
#if HEADSTART_CONCEPTS
    return ranges::iter_move(current_ + n);
#else
    if constexpr (is_reference_v<reference>) {
      // For Visual Studio a cast of current_[n] itself is no constant.
      auto &&element = current_[n];
      return static_cast<reference>(element);
    } else {
      return current_[n];
    }
#endif
  }

  constexpr move_iterator &operator++() {
    ++current_;
    return *this;
  }
#if HEADSTART_CONCEPTS
  // Nobody can go back to where an iterator was that only reads once.
  constexpr void operator++(int) { ++current_; }
#endif
  constexpr move_iterator operator++(int)
#if HEADSTART_CONCEPTS
    requires forward_iterator<It>
#endif
  {
    move_iterator old = *this;
    ++current_;
    return old;
  }
  constexpr move_iterator &operator--() {
    --current_;
    return *this;
  }
  constexpr move_iterator operator--(int) {
    move_iterator old = *this;
    --current_;
    return old;
  }
  constexpr move_iterator &operator+=(difference_type n) {
    current_ += n;
    return *this;
  }
  constexpr move_iterator &operator-=(difference_type n) {
    current_ -= n;
    return *this;
  }
  [[nodiscard]] constexpr move_iterator operator+(difference_type n) const {
    return move_iterator(current_ + n);
  }
  [[nodiscard]] constexpr move_iterator operator-(difference_type n) const {
    return move_iterator(current_ - n);
  }

#if HEADSTART_CONCEPTS
  [[nodiscard]] friend constexpr reference
  iter_move(const move_iterator &it) noexcept(
      noexcept(ranges::iter_move(it.current_))) {
    return ranges::iter_move(it.current_);
  }
#endif

private:
  It current_;
};

template <class It>
[[nodiscard]] constexpr move_iterator<It>
operator+(typename move_iterator<It>::difference_type n,
          const move_iterator<It> &it) {
  return it + n;
}
template <class It, class Other>
[[nodiscard]] constexpr auto operator-(const move_iterator<It> &a,
                                       const move_iterator<Other> &b)
    -> decltype(a.base() - b.base()) {
  return a.base() - b.base();
}
// The iterator inside needn't have more than these two.
HEADSTART_INNER_RELATION(move_iterator, ==, ==);
HEADSTART_INNER_RELATION(move_iterator, <, <);
HEADSTART_MIXED_RELATIONS(move_iterator);
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
template <class It, class Other>
[[nodiscard]] constexpr auto operator<=>(const move_iterator<It> &a,
                                         const move_iterator<Other> &b)
    -> detail::inner_order<It, Other> {
  return a.base() <=> b.base();
}
#endif

template <class It, class... Never>
[[nodiscard]] constexpr move_iterator<It>
make_move_iterator(It it, detail::never<Never>...) {
  return move_iterator<It>(static_cast<It &&>(it));
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
