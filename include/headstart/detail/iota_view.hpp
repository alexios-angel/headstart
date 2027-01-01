#ifndef HEADSTART_DETAIL_IOTA_VIEW_HPP
#define HEADSTART_DETAIL_IOTA_VIEW_HPP

#include "empty_view.hpp"
#include "range_steps.hpp"
#include "sentinels.hpp"
#include "view_interface.hpp"
#include "view_iterator.hpp"
#include "view_part.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Values that follow one another: views::iota(1, 10) are the numbers 1 to 9.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_iota {
/// The distance between two values. For whole numbers it has room for every
/// distance there is, as far as a type is large enough.
template <class W>
using distance =
    conditional_t<integral<W> && sizeof(iter_difference_t<W>) <= sizeof(W) &&
                      sizeof(W) <= sizeof(long long),
                  long long, iter_difference_t<W>>;

template <class W>
concept decrementable = incrementable<W> && requires(W value) {
  { --value } -> same_as<W &>;
  { value-- } -> same_as<W>;
};
template <class W>
concept advanceable = decrementable<W> && totally_ordered<W> &&
                      requires(W value, const W other, const distance<W> n) {
                        { value += n } -> same_as<W &>;
                        { value -= n } -> same_as<W &>;
                        W(other + n);
                        W(n + other);
                        W(other - n);
                        { other - other } -> convertible_to<distance<W>>;
                      };

template <class W>
inline constexpr detail::level strength =
    advanceable<W>     ? detail::level::random_access
    : decrementable<W> ? detail::level::bidirectional
    : incrementable<W> ? detail::level::forward
                       : detail::level::input;
/// The elements are only values, so an algorithm of C++17 reads each of them
/// only once.
template <class W>
inline constexpr detail::level old_strength =
    incrementable<W> && integral<distance<W>> ? detail::level::input
                                              : detail::level::none;

/// The value that comes n steps after another one. All of this is done without
/// a sign. Then numbers go back by going around, and a distance that is too
/// large for its type leads to the right one as well.
template <class W> constexpr W step(const W &value, distance<W> n) {
  if constexpr (integral<W>) {
    using number =
        conditional_t<signed_integral<W>, detail::unsigned_of<distance<W>>, W>;
    return static_cast<W>(static_cast<number>(value) + static_cast<number>(n));
  } else {
    return W(value + n);
  }
}
/// The number of steps from one value to another.
template <class W> constexpr distance<W> steps(const W &from, const W &to) {
  if constexpr (integral<W>) {
    using number = detail::unsigned_of<distance<W>>;
    return static_cast<distance<W>>(static_cast<number>(to) -
                                    static_cast<number>(from));
  } else {
    return static_cast<distance<W>>(to - from);
  }
}

/// The base class of an iterator that is compared as its value is. GCC 10
/// doesn't let a friend of the iterator name it.
template <class Self> struct ordered {
#if HEADSTART_SPACESHIP
  template <same_as<Self> It>
    requires totally_ordered<iter_value_t<It>>
  [[nodiscard]] friend constexpr auto operator<=>(const It &a, const Self &b)
      -> detail::three_way_of<iter_value_t<It>, iter_value_t<It>> {
    return *a <=> *b;
  }
#endif
};

template <class A, class B>
using unsigned_of_both =
    decltype(detail::unsigned_of<decltype(+declval<A>())>() +
             detail::unsigned_of<decltype(+declval<B>())>());
} // namespace detail_iota

/// A value and those that follow it, up to another one or without an end.
template <weakly_incrementable W, semiregular Bound = unreachable_sentinel_t>
  requires detail::equality_comparable_both_ways<W, Bound> && copyable<W>
class iota_view : public view_interface<iota_view<W, Bound>> {
  class iterator;
  class sentinel;
  using last_type = conditional_t<
      same_as<W, Bound>, iterator,
      conditional_t<same_as<Bound, unreachable_sentinel_t>, Bound, sentinel>>;

  HEADSTART_NO_UNIQUE_ADDRESS W value_ = W();
  HEADSTART_NO_UNIQUE_ADDRESS Bound bound_ = Bound();

  static constexpr Bound bound_of(const last_type &last) {
    if constexpr (same_as<Bound, unreachable_sentinel_t>) {
      return last;
    } else {
      return last.value_;
    }
  }

public:
  iota_view()
    requires default_initializable<W>
  = default;
  constexpr explicit iota_view(W value) : value_(static_cast<W &&>(value)) {}
  constexpr explicit iota_view(type_identity_t<W> value,
                               type_identity_t<Bound> bound)
      : value_(static_cast<W &&>(value)), bound_(static_cast<Bound &&>(bound)) {
    if constexpr (totally_ordered_with<W, Bound>) {
      HEADSTART_EXPECT(static_cast<bool>(value_ <= bound_),
                       "views::iota from a value to a smaller one");
    }
  }
  constexpr explicit iota_view(iterator first, last_type last);

  [[nodiscard]] constexpr iterator begin() const { return iterator(value_); }
  [[nodiscard]] constexpr auto end() const {
    if constexpr (same_as<Bound, unreachable_sentinel_t>) {
      return unreachable_sentinel;
    } else {
      return last_type(bound_);
    }
  }
  [[nodiscard]] constexpr bool empty() const { return value_ == bound_; }

  [[nodiscard]] constexpr auto size() const
    requires(same_as<W, Bound> && detail_iota::advanceable<W>) ||
            (integral<W> && integral<Bound>) || sized_sentinel_for<Bound, W>
  {
    if constexpr (integral<W> && integral<Bound>) {
      using unsigned_type = detail_iota::unsigned_of_both<W, Bound>;
      return static_cast<unsigned_type>(static_cast<unsigned_type>(bound_) -
                                        static_cast<unsigned_type>(value_));
    } else {
      const auto n = bound_ - value_;
      return static_cast<detail::unsigned_of<remove_cv_t<decltype(n)>>>(n);
    }
  }
};

template <class W, class Bound>
  requires(!integral<W> || !integral<Bound> ||
           signed_integral<W> == signed_integral<Bound>)
iota_view(W, Bound) -> iota_view<W, Bound>;
template <class W, class Bound>
inline constexpr bool enable_borrowed_range<iota_view<W, Bound>> = true;

template <weakly_incrementable W, semiregular Bound>
  requires detail::equality_comparable_both_ways<W, Bound> && copyable<W>
class iota_view<W, Bound>::iterator
    : public detail_walk::stepping<iterator, detail_iota::distance<W>,
                                   detail_iota::strength<W>,
                                   detail_iota::old_strength<W>>,
      public detail_iota::ordered<iota_view<W, Bound>::iterator> {
  using distance = detail_iota::distance<W>;
  static constexpr bool jumps = detail_iota::advanceable<W>;
  W value_ = W();

  friend iota_view;

public:
  using value_type = W;

  iterator()
    requires default_initializable<W>
  = default;
  constexpr explicit iterator(W value) : value_(static_cast<W &&>(value)) {}

  [[nodiscard]] constexpr W operator*() const
      noexcept(is_nothrow_constructible_v<W, const W &>) {
    return value_;
  }
  [[nodiscard]] constexpr W operator[](distance n) const
    requires jumps
  {
    return detail_iota::step(value_, n);
  }

  using iterator::stepping::operator++;
  using iterator::stepping::operator--;
  constexpr iterator &operator++() {
    ++value_;
    return *this;
  }
  constexpr iterator &operator--()
    requires detail_iota::decrementable<W>
  {
    --value_;
    return *this;
  }
  constexpr iterator &operator+=(distance n)
    requires jumps
  {
    if constexpr (integral<W>) {
      value_ = detail_iota::step(value_, n);
    } else {
      value_ += n;
    }
    return *this;
  }
  constexpr iterator &operator-=(distance n)
    requires jumps
  {
    if constexpr (integral<W>) {
      value_ = detail_iota::step(value_, detail::opposite(n));
    } else {
      value_ -= n;
    }
    return *this;
  }

  [[nodiscard]] friend constexpr bool operator==(const iterator &a,
                                                 const iterator &b)
    requires equality_comparable<W>
  {
    return a.value_ == b.value_;
  }
  [[nodiscard]] friend constexpr bool operator<(const iterator &a,
                                                const iterator &b)
    requires totally_ordered<W>
  {
    return a.value_ < b.value_;
  }
  [[nodiscard]] friend constexpr distance operator-(const iterator &a,
                                                    const iterator &b)
    requires jumps
  {
    return detail_iota::steps(b.value_, a.value_);
  }
};

/// The end, if it has another type than the values.
template <weakly_incrementable W, semiregular Bound>
  requires detail::equality_comparable_both_ways<W, Bound> && copyable<W>
class iota_view<W, Bound>::sentinel {
  Bound value_ = Bound();

  friend iota_view;

public:
  sentinel() = default;
  constexpr explicit sentinel(Bound bound)
      : value_(static_cast<Bound &&>(bound)) {}

  [[nodiscard]] friend constexpr bool operator==(const iterator &it,
                                                 const sentinel &last) {
    return *it == last.value_;
  }
  [[nodiscard]] friend constexpr iter_difference_t<W>
  operator-(const iterator &it, const sentinel &last)
    requires sized_sentinel_for<Bound, W>
  {
    return *it - last.value_;
  }
  [[nodiscard]] friend constexpr iter_difference_t<W>
  operator-(const sentinel &last, const iterator &it)
    requires sized_sentinel_for<Bound, W>
  {
    return last.value_ - *it;
  }
};

template <weakly_incrementable W, semiregular Bound>
  requires detail::equality_comparable_both_ways<W, Bound> && copyable<W>
constexpr iota_view<W, Bound>::iota_view(iterator first, last_type last)
    : iota_view(first.value_, iota_view::bound_of(last)) {}

namespace detail_view {
/// Some of the numbers are numbers in a row, too.
template <class W, class Bound>
  requires random_access_range<iota_view<W, Bound>> &&
           sized_range<iota_view<W, Bound>>
struct part_of<iota_view<W, Bound>> {
  using view_type = iota_view<W, Bound>;
  using distance = range_difference_t<view_type>;

  [[nodiscard]] static constexpr iota_view<W, W> first(const view_type &view,
                                                       distance n) {
    const auto first = view.begin();
    return iota_view<W, W>(*first, *(first + detail_view::at_most(view, n)));
  }
  [[nodiscard]] static constexpr view_type rest(const view_type &view,
                                                distance n) {
    return view_type(view.begin() + detail_view::at_most(view, n), view.end());
  }
};
} // namespace detail_view

namespace views {
namespace detail_iota {
struct maker {
  template <class W>
  [[nodiscard]] constexpr auto operator()(W &&value) const
      -> iota_view<decay_t<W>> {
    return iota_view<decay_t<W>>(static_cast<W &&>(value));
  }
  template <class W, class Bound>
  [[nodiscard]] constexpr auto operator()(W &&value, Bound &&bound) const
      -> decltype(iota_view(static_cast<W &&>(value),
                            static_cast<Bound &&>(bound))) {
    return iota_view(static_cast<W &&>(value), static_cast<Bound &&>(bound));
  }
};
struct from_nothing {
  template <class T>
    requires integral<remove_cvref_t<T>>
  [[nodiscard]] constexpr auto operator()(T n) const {
    return iota_view<T, T>(T(0), n);
  }
};
} // namespace detail_iota
/// A value and those that follow, for ever or up to another one, which isn't
/// in it any more:
///
///     for (int n : hs::views::iota(1, 10)) { ... }
inline constexpr detail_iota::maker iota{};
/// The numbers from 0 on, so many of them.
inline constexpr detail_iota::from_nothing indices{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
