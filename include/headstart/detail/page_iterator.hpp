#ifndef HEADSTART_DETAIL_PAGE_ITERATOR_HPP
#define HEADSTART_DETAIL_PAGE_ITERATOR_HPP

#include "iterator_traits.hpp"
#include "relations.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Elements on pages: pieces of memory of the same length, and an array of
/// pointers that leads to them. So they can grow at both ends, and none of them
/// has to move.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// A page has 2 to the power of this many elements, so that no division is
/// needed to find one. It has up to 1024 bytes, which is a size that allocators
/// are quick with, but at least 8 elements.
template <class T> constexpr unsigned bits_of_page() noexcept {
  unsigned bits = 3;
  while (sizeof(T) << (bits + 1) <= 1024) {
    ++bits;
  }
  return bits;
}
template <class T>
inline constexpr unsigned page_bits = detail::bits_of_page<T>();
template <class T>
inline constexpr ptrdiff_t page_length =
    static_cast<ptrdiff_t>(static_cast<size_t>(1) << page_bits<T>);

/// The place of an element. All of it is null where there is no page. A place
/// is never at the limit of its page, but at the beginning of the next one.
template <class T> struct page_place {
  T *at = nullptr;
  T *limit = nullptr; ///< The end of the page.
  T **page = nullptr; ///< What leads to the page.

  constexpr void turn_to(T **other) noexcept {
    page = other;
    at = *other;
    limit = at + page_length<T>;
  }
  /// Goes on by so many elements of this page.
  constexpr void pass(ptrdiff_t count) noexcept {
    at += count;
#if HEADSTART_GCC // Loops become faster with it, and slower in clang.
    if (__builtin_expect(at == limit, 0)) {
#else
    if (at == limit) {
#endif
      turn_to(page + 1);
    }
  }
  constexpr void step_back() noexcept {
    if (at == limit - page_length<T>) {
      turn_to(page - 1);
      at = limit;
    }
    --at;
  }
  /// Goes this many elements on, or back if the number is negative.
  constexpr void go(ptrdiff_t count) noexcept {
    if (count != 0) {
      const ptrdiff_t number = count + page_length<T> - (limit - at);
      // NOLINTNEXTLINE(hicpp-signed-bitwise): it rounds down, also below 0.
      turn_to(page + (number >> page_bits<T>));
      at +=
          static_cast<size_t>(number) & static_cast<size_t>(page_length<T> - 1);
    }
  }
  /// The place that is this many elements away.
  [[nodiscard]] constexpr page_place away(ptrdiff_t count) const noexcept {
    page_place other = *this;
    other.go(count);
    return other;
  }
  /// How many elements there are from another place to this one.
  [[nodiscard]] constexpr ptrdiff_t
  behind(const page_place &other) const noexcept {
    const ptrdiff_t pages = (page - other.page) * page_length<T>;
    return pages + (other.limit - other.at) - (limit - at);
  }
  /// How many of `count` elements are on this page, from here on, or before
  /// this place.
  [[nodiscard]] constexpr ptrdiff_t row(ptrdiff_t count) const noexcept {
    return count < limit - at ? count : limit - at;
  }
  [[nodiscard]] constexpr ptrdiff_t row_before(ptrdiff_t count) const noexcept {
    const ptrdiff_t here = at - (limit - page_length<T>);
    const ptrdiff_t all = here != 0 ? here : page_length<T>;
    return count < all ? count : all;
  }
};

/// Calls step(first, last, to) for rows of elements that are on one page, here
/// and at another place, until all are done.
template <class T, class Step>
constexpr void each_row(page_place<T> from, ptrdiff_t count, page_place<T> to,
                        Step step) {
  while (count != 0) {
    const ptrdiff_t row = to.row(from.row(count));
    step(from.at, from.at + row, to.at);
    from.pass(row);
    to.pass(row);
    count -= row;
  }
}
/// The same from the last row to the first. Both places are behind the last
/// element.
template <class T, class Step>
constexpr void each_row_back(page_place<T> from, ptrdiff_t count,
                             page_place<T> to, Step step) {
  while (count != 0) {
    const ptrdiff_t row = to.row_before(from.row_before(count));
    from.go(-row);
    to.go(-row);
    step(from.at, from.at + row, to.at);
    count -= row;
  }
}

/// An iterator over elements on pages. T is const if it only reads.
template <class T> class page_iterator {
public:
  using iterator_category = std_tag<level::random_access>;
  using value_type = remove_cv_t<T>;
  using difference_type = ptrdiff_t;
  using pointer = T *;
  using reference = T &;

  constexpr page_iterator() noexcept = default;
  explicit constexpr page_iterator(const page_place<value_type> &spot) noexcept
      : spot_(spot) {}
  /// One that only reads can be made of one that also writes.
  template <class U, enable_if_t<is_same_v<const U, T>, int> = 0>
  constexpr page_iterator(const page_iterator<U> &other) noexcept
      : spot_(other.spot()) {}

  /// For a container.
  [[nodiscard]] constexpr const page_place<value_type> &spot() const noexcept {
    return spot_;
  }

  [[nodiscard]] constexpr T &operator*() const noexcept { return *spot_.at; }
  [[nodiscard]] constexpr T *operator->() const noexcept { return spot_.at; }
  [[nodiscard]] constexpr T &operator[](difference_type n) const noexcept {
    return *(*this + n);
  }

  constexpr page_iterator &operator++() noexcept {
    spot_.pass(1);
    return *this;
  }
  constexpr page_iterator operator++(int) noexcept {
    const page_iterator old = *this;
    ++*this;
    return old;
  }
  constexpr page_iterator &operator--() noexcept {
    spot_.step_back();
    return *this;
  }
  constexpr page_iterator operator--(int) noexcept {
    const page_iterator old = *this;
    --*this;
    return old;
  }
  constexpr page_iterator &operator+=(difference_type n) noexcept {
    spot_.go(n);
    return *this;
  }
  constexpr page_iterator &operator-=(difference_type n) noexcept {
    spot_.go(-n);
    return *this;
  }
  [[nodiscard]] constexpr page_iterator
  operator+(difference_type n) const noexcept {
    page_iterator other = *this;
    other += n;
    return other;
  }
  [[nodiscard]] friend constexpr page_iterator
  operator+(difference_type n, const page_iterator &it) noexcept {
    return it + n;
  }
  [[nodiscard]] constexpr page_iterator
  operator-(difference_type n) const noexcept {
    page_iterator other = *this;
    other -= n;
    return other;
  }

private:
  page_place<value_type> spot_;
};

template <class T, class U>
[[nodiscard]] constexpr ptrdiff_t
operator-(const page_iterator<T> &a, const page_iterator<U> &b) noexcept {
  return a.spot().behind(b.spot());
}
template <class T, class U>
[[nodiscard]] constexpr bool operator==(const page_iterator<T> &a,
                                        const page_iterator<U> &b) noexcept {
  if (HEADSTART_IN_CONSTANT20) {
    // There GCC 11 can't compare places on two pages.
    return a.spot().page == b.spot().page && a.spot().at == b.spot().at;
  }
  return a.spot().at == b.spot().at;
}
// No constant can say which of two pages comes first in memory.
template <class T, class U>
[[nodiscard]] constexpr bool operator<(const page_iterator<T> &a,
                                       const page_iterator<U> &b) noexcept {
  return a.spot().page == b.spot().page ? a.spot().at < b.spot().at
                                        : a.spot().page < b.spot().page;
}
HEADSTART_MIXED_RELATIONS(page_iterator);
#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
template <class T, class U>
[[nodiscard]] constexpr auto operator<=>(const page_iterator<T> &a,
                                         const page_iterator<U> &b) noexcept
    -> three_way_of<T *, U *> {
  return a.spot().page == b.spot().page ? a.spot().at <=> b.spot().at
                                        : a.spot().page <=> b.spot().page;
}
#endif

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
