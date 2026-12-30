#ifndef HEADSTART_DETAIL_RANGE_PLACES_HPP
#define HEADSTART_DETAIL_RANGE_PLACES_HPP

#include "predicates.hpp"
#include "range_shapes.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The classic algorithms that move elements, for the iterators of ranges.
///
/// An iterator of C++20 may make a new object when it is read, as that of a
/// zip_view does, or it may have a way of its own to move an element away or to
/// exchange two. The classic algorithms know nothing of this. So they get such
/// an iterator as a `places`, whose elements do the right thing when they are
/// assigned or exchanged. All others they get as they are.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {
template <class T>
inline constexpr bool is_plain_order<ranges::greater, T> =
    is_plain_less<by_less, T>;
} // namespace detail

namespace ranges {
namespace detail_algorithms {

/// Whether iterator_traits says how far away two of these iterators can be. For
/// some of them only iter_difference_t knows.
template <class It>
concept has_classic_traits =
    same_as<typename iterator_traits<It>::difference_type,
            iter_difference_t<It>>;
/// Whether the elements are objects that can be moved and exchanged as usual.
template <class It>
inline constexpr bool is_plain =
    has_classic_traits<It> &&
    same_as<iter_reference_t<It>, iter_value_t<It> &> &&
    !detail_iter_move::moves_itself<It &> &&
    !detail_iter_swap::swaps_itself<It &, It &>;
/// This one has its own ways, but they are those of the iterator inside.
template <class It>
inline constexpr bool is_plain<reverse_iterator<It>> = is_plain<It>;

/// An element that only its iterator can read, move and exchange. Nobody can
/// copy it, so a value that takes everything can't take it for one.
template <class It> struct place {
  using value = iter_value_t<It>;
  It at;

  constexpr explicit place(const It &it) : at(it) {}
  place(const place &) = delete;
  const place &operator=(const place &) const = delete;
  // NOLINTBEGIN(performance-noexcept-*): elements may throw when they move.
  constexpr const place &operator=(place &&other) const {
    *at = ranges::iter_move(other.at);
    return *this;
  }
  template <class T> constexpr const place &operator=(T &&other) const {
    *at = static_cast<T &&>(other);
    return *this;
  }
  constexpr explicit operator value() const { return ranges::iter_move(at); }
  friend constexpr void swap(place &&a, place &&b) {
    ranges::iter_swap(a.at, b.at);
  }
  // NOLINTEND(performance-noexcept-*)
};
/// An iterator that gives these.
template <class It> struct places {
  using value_type = iter_value_t<It>;
  using difference_type = iter_difference_t<It>;
  using reference = place<It>;
  using pointer = void;
  using iterator_category = conditional_t<
      random_access_iterator<It>, random_access_iterator_tag,
      conditional_t<bidirectional_iterator<It>, bidirectional_iterator_tag,
                    forward_iterator_tag>>;

  It at;

  constexpr reference operator*() const { return reference(at); }
  constexpr reference operator[](difference_type n) const {
    return reference(at + n);
  }
  constexpr places &operator++() {
    ++at;
    return *this;
  }
  constexpr places &operator--() {
    --at;
    return *this;
  }
  constexpr places &operator+=(difference_type n) {
    at += n;
    return *this;
  }
  constexpr places &operator-=(difference_type n) {
    at -= n;
    return *this;
  }
  friend constexpr places operator+(const places &it, difference_type n) {
    return {it.at + n};
  }
  friend constexpr places operator-(const places &it, difference_type n) {
    return {it.at - n};
  }
  friend constexpr difference_type operator-(const places &a, const places &b) {
    return a.at - b.at;
  }
  friend constexpr bool operator==(const places &a, const places &b) {
    return a.at == b.at;
  }
  friend constexpr bool operator<(const places &a, const places &b) {
    return a.at < b.at;
  }
};

/// An iterator as the classic algorithms get it, and as they give it back.
template <class It> constexpr auto enter(const It &it) {
  if constexpr (is_plain<It>) {
    return it;
  } else {
    return places<It>{it};
  }
}
template <class It> constexpr It leave(const It &it) { return it; }
template <class It> constexpr It leave(const places<It> &it) { return it.at; }

/// A function and a projection for the elements of a range. The concepts only
/// promise that both take a `value &` or what the iterator gives, but a classic
/// algorithm may hold an element as const.
template <class It, class F, class By> struct asks {
  using value = iter_value_t<It>;
  F &f;
  By &by;

  static constexpr value &look(const value &x) {
    return const_cast<value &>(x);
  }
  static constexpr iter_reference_t<It> look(const place<It> &x) {
    return *x.at;
  }
  template <class T> constexpr bool operator()(const T &x) const {
    return detail::truth(detail::invoke(f, detail::invoke(by, look(x))));
  }
  template <class T, class U>
  constexpr bool operator()(const T &a, const U &b) const {
    return detail::truth(detail::invoke(f, detail::invoke(by, look(a)),
                                        detail::invoke(by, look(b))));
  }
};
template <class It, class F, class By>
constexpr asks<It, F, By> ask(F &f, By &by) {
  return {f, by};
}
/// The same for a comparison. The classic algorithms know some of them, and
/// have a shorter way then.
template <class It, class F, class By> constexpr auto ask_order(F &f, By &by) {
  constexpr bool is_direct = is_plain<It> && is_same_v<By, identity>;
  if constexpr (is_direct && is_same_v<F, ranges::less>) {
    return detail::by_less();
  } else if constexpr (is_direct &&
                       detail::is_plain_order<F, iter_value_t<It>>) {
    return f;
  } else {
    return detail_algorithms::ask<It>(f, by);
  }
}

} // namespace detail_algorithms
} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
