#ifndef HEADSTART_DETAIL_COUNTED_ITERATOR_HPP
#define HEADSTART_DETAIL_COUNTED_ITERATOR_HPP

#include "relations.hpp"
#include "sentinels.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// An iterator that knows how many elements are left.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
template <class It> struct counted_concept {};
template <class It>
  requires requires { typename It::iterator_concept; }
struct counted_concept<It> {
  using iterator_concept = typename It::iterator_concept;
};
template <class It> struct counted_category {};
template <class It>
  requires requires { typename It::iterator_category; }
struct counted_category<It> {
  using iterator_category = typename It::iterator_category;
};
template <class It> struct counted_value {};
template <indirectly_readable It> struct counted_value<It> {
  using value_type = iter_value_t<It>;
};
} // namespace detail

/// Goes through the same elements as another iterator. It is at the end, and
/// equal to default_sentinel, when its count is 0.
template <input_or_output_iterator It>
class counted_iterator : public detail::counted_concept<It>,
                         public detail::counted_category<It>,
                         public detail::counted_value<It> {
public:
  using iterator_type = It;
  using difference_type = iter_difference_t<It>;

  constexpr counted_iterator()
    requires default_initializable<It>
  = default;
  constexpr counted_iterator(It it, difference_type count)
      : current_(static_cast<It &&>(it)), left_(count) {}
  template <class Other>
    requires convertible_to<const Other &, It>
  constexpr counted_iterator(const counted_iterator<Other> &other)
      : current_(other.current_), left_(other.left_) {}
  template <class Other>
    requires assignable_from<It &, const Other &>
  constexpr counted_iterator &operator=(const counted_iterator<Other> &other) {
    current_ = other.current_;
    left_ = other.left_;
    return *this;
  }

  [[nodiscard]] constexpr const It &base() const & noexcept { return current_; }
  [[nodiscard]] constexpr It base() && { return static_cast<It &&>(current_); }
  [[nodiscard]] constexpr difference_type count() const noexcept {
    return left_;
  }

  [[nodiscard]] constexpr decltype(auto) operator*() { return *current_; }
  [[nodiscard]] constexpr decltype(auto) operator*() const
    requires detail::dereferenceable<const It>
  {
    return *current_;
  }
  [[nodiscard]] constexpr auto operator->() const noexcept
    requires contiguous_iterator<It>
  {
    return headstart::to_address(current_);
  }
  [[nodiscard]] constexpr decltype(auto) operator[](difference_type n) const
    requires random_access_iterator<It>
  {
    return current_[n];
  }

  constexpr counted_iterator &operator++() {
    ++current_;
    --left_;
    return *this;
  }
  constexpr decltype(auto) operator++(int) {
#if HEADSTART_EXCEPTIONS
    --left_;
    try {
      return current_++;
    } catch (...) {
      ++left_;
      throw;
    }
#else
    --left_;
    return current_++;
#endif
  }
  constexpr counted_iterator operator++(int)
    requires forward_iterator<It>
  {
    counted_iterator old = *this;
    ++*this;
    return old;
  }
  constexpr counted_iterator &operator--()
    requires bidirectional_iterator<It>
  {
    --current_;
    ++left_;
    return *this;
  }
  constexpr counted_iterator operator--(int)
    requires bidirectional_iterator<It>
  {
    counted_iterator old = *this;
    --*this;
    return old;
  }
  constexpr counted_iterator &operator+=(difference_type n)
    requires random_access_iterator<It>
  {
    current_ += n;
    left_ -= n;
    return *this;
  }
  constexpr counted_iterator &operator-=(difference_type n)
    requires random_access_iterator<It>
  {
    current_ -= n;
    left_ += n;
    return *this;
  }
  [[nodiscard]] constexpr counted_iterator operator+(difference_type n) const
    requires random_access_iterator<It>
  {
    return counted_iterator(current_ + n, left_ - n);
  }
  [[nodiscard]] friend constexpr counted_iterator
  operator+(difference_type n, const counted_iterator &it)
    requires random_access_iterator<It>
  {
    return it + n;
  }
  [[nodiscard]] constexpr counted_iterator operator-(difference_type n) const
    requires random_access_iterator<It>
  {
    return counted_iterator(current_ - n, left_ + n);
  }

  // One that has less left is further on.
  template <common_with<It> Other>
  [[nodiscard]] friend constexpr iter_difference_t<Other>
  operator-(const counted_iterator &a, const counted_iterator<Other> &b) {
    return b.count() - a.count();
  }
  [[nodiscard]] friend constexpr difference_type
  operator-(const counted_iterator &it, default_sentinel_t) noexcept {
    return -it.left_;
  }
  [[nodiscard]] friend constexpr difference_type
  operator-(default_sentinel_t, const counted_iterator &it) noexcept {
    return it.left_;
  }
  [[nodiscard]] friend constexpr bool operator==(const counted_iterator &it,
                                                 default_sentinel_t) noexcept {
    return it.left_ == 0;
  }
  [[nodiscard]] friend constexpr detail::moved_reference<It>
  iter_move(const counted_iterator &it) noexcept(
      noexcept(ranges::iter_move(it.current_)))
    requires input_iterator<It>
  {
    return ranges::iter_move(it.current_);
  }
  template <indirectly_swappable<It> Other>
  friend constexpr void
  iter_swap(const counted_iterator &a,
            const counted_iterator<Other>
                &b) noexcept(noexcept(ranges::iter_swap(a.base(), b.base()))) {
    ranges::iter_swap(a.base(), b.base());
  }

private:
  template <input_or_output_iterator Other> friend class counted_iterator;

  It current_ = It();
  difference_type left_ = 0;
};

// One that has less left is greater.
// NOLINTBEGIN(bugprone-macro-parentheses)
#define HEADSTART_COUNTED_RELATION(sign)                                       \
  template <class It, common_with<It> Other>                                   \
  [[nodiscard]] constexpr bool operator sign(                                  \
      const counted_iterator<It> &a, const counted_iterator<Other> &b) {       \
    return b.count() sign a.count();                                           \
  }                                                                            \
  static_assert(true)
// NOLINTEND(bugprone-macro-parentheses)
HEADSTART_COUNTED_RELATION(==);
HEADSTART_COUNTED_RELATION(<);
HEADSTART_COUNTED_RELATION(>);
HEADSTART_COUNTED_RELATION(<=);
HEADSTART_COUNTED_RELATION(>=);
#undef HEADSTART_COUNTED_RELATION
template <class It, common_with<It> Other>
[[nodiscard]] constexpr auto operator<=>(const counted_iterator<It> &a,
                                         const counted_iterator<Other> &b)
    -> detail::known<std::strong_ordering, It, Other> {
  return b.count() <=> a.count();
}

template <input_iterator It>
  requires(!detail::has_plain_traits<It>)
struct iterator_traits<counted_iterator<It>> : iterator_traits<It> {
  using pointer =
      conditional_t<contiguous_iterator<It>,
                    remove_reference_t<iter_reference_t<It>> *, void>;
};

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
