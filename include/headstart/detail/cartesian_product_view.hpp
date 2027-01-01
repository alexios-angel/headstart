#ifndef HEADSTART_DETAIL_CARTESIAN_PRODUCT_VIEW_HPP
#define HEADSTART_DETAIL_CARTESIAN_PRODUCT_VIEW_HPP

#include "all_view.hpp"
#include "arithmetic.hpp"
#include "range_packs.hpp"
#include "range_steps.hpp"
#include "saturating.hpp"
#include "sentinels.hpp"
#include "single_view.hpp"
#include "tuple_common.hpp"
#include "view_iterator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Each element of one range with each of others: views::cartesian_product.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_product {
using detail::level;

/// The end of such a range is known without a way through it.
template <class R>
concept has_end = common_range<R> || (sized_range<R> && random_access_range<R>);
template <has_end R> constexpr iterator_t<R> end_of(R &range) {
  if constexpr (common_range<R>) {
    return ranges::end(range);
  } else {
    return ranges::begin(range) + ranges::distance(range);
  }
}

/// What an iterator can do. It goes through all ranges but the first one again
/// and again, so on the way back it has to find their ends.
template <class First, class... R> constexpr level find_strength() noexcept {
  if constexpr (random_access_range<First> &&
                ((random_access_range<R> && sized_range<R>) && ...)) {
    return level::random_access;
  } else if constexpr (bidirectional_range<First> &&
                       ((bidirectional_range<R> && has_end<R>) && ...)) {
    return level::bidirectional;
  } else {
    return forward_range<First> ? level::forward : level::input;
  }
}

template <class R>
concept measured =
    sized_range<R> && sized_sentinel_for<iterator_t<R>, iterator_t<R>>;
/// Whether an iterator knows how far Last is, an iterator or end of the first
/// range.
template <class Last, class First, class... R>
inline constexpr bool knows_distance =
    sized_sentinel_for<Last, iterator_t<First>> && (measured<R> && ...);

/// A few ranges have so many combinations that 32 bits can't count them.
template <class... R>
inline constexpr bool needs_more_bits = sizeof...(R) > 1 &&
                                        sizeof(ptrdiff_t) < sizeof(long long);
template <class... R>
using distance =
    common_type_t<conditional_t<needs_more_bits<R...>, long long, ptrdiff_t>,
                  range_difference_t<R>...>;

template <class Self, bool Const, class... V>
using steps = detail_walk::stepping<
    Self, distance<detail::maybe_const<Const, V>...>,
    detail_product::find_strength<detail::maybe_const<Const, V>...>(),
    level::input>;
} // namespace detail_product

/// Each combination of an element of the first range with one of each other
/// range. The last range is the fastest, as in loops inside of loops.
template <input_range First, class... V>
  requires view<First> && detail_packs::are_forward_views<V...>
class cartesian_product_view
    : public view_interface<cartesian_product_view<First, V...>> {
  template <bool Const> class iterator;
  static constexpr bool simple =
      detail_view::simple<First> && (detail_view::simple<V> && ...);

  tuple<First, V...> bases_;

  /// How many combinations there are, or the largest number if there are more.
  /// So a container sees that it can't have them.
  template <class Bases, size_t... I>
  static constexpr auto count(Bases &bases, index_sequence<I...> /*all*/) {
    using least = conditional_t<detail_product::needs_more_bits<First, V...>,
                                unsigned long long, size_t>;
    using size =
        common_type_t<least,
                      decltype(ranges::size(headstart::get<I>(bases)))...>;
    size all = 1;
    ((all = headstart::saturating_mul(
          all, static_cast<size>(ranges::size(headstart::get<I>(bases))))),
     ...);
    return all;
  }

public:
  cartesian_product_view() = default;
  constexpr explicit cartesian_product_view(First first, V... others)
      : bases_(static_cast<First &&>(first), static_cast<V &&>(others)...) {}

  [[nodiscard]] constexpr iterator<false> begin()
    requires(!simple)
  {
    return iterator<false>(*this);
  }
  [[nodiscard]] constexpr iterator<true> begin() const
    requires detail_packs::are_ranges<const First, const V...>
  {
    return iterator<true>(*this);
  }
  [[nodiscard]] constexpr iterator<false> end()
    requires(!simple && detail_product::has_end<First>)
  {
    return iterator<false>(*this).at_end();
  }
  [[nodiscard]] constexpr iterator<true> end() const
    requires detail_product::has_end<const First> &&
             detail_packs::are_ranges<const V...>
  {
    return iterator<true>(*this).at_end();
  }
  [[nodiscard]] constexpr default_sentinel_t end() const noexcept {
    return default_sentinel;
  }

  [[nodiscard]] constexpr auto size()
    requires detail_packs::are_sized<First, V...>
  {
    return count(bases_, index_sequence_for<First, V...>());
  }
  [[nodiscard]] constexpr auto size() const
    requires detail_packs::are_sized<const First, const V...>
  {
    return count(bases_, index_sequence_for<First, V...>());
  }
};
template <class... R>
cartesian_product_view(R &&...) -> cartesian_product_view<views::all_t<R>...>;

template <input_range First, class... V>
  requires view<First> && detail_packs::are_forward_views<V...>
template <bool Const>
// The parentheses are for Visual Studio 2022, as in zip_view.
class cartesian_product_view<First, V...>::iterator
    : public detail_product::steps<iterator<(Const)>, (Const), First, V...> {
  using parent = detail::maybe_const<Const, cartesian_product_view>;
  using first = detail::maybe_const<Const, First>;
  using all_places =
      tuple<iterator_t<first>, iterator_t<detail::maybe_const<Const, V>>...>;
  using all = index_sequence_for<First, V...>;
  using others = index_sequence_for<V...>;
  using level = detail::level;
  static constexpr level strength =
      detail_product::find_strength<first, detail::maybe_const<Const, V>...>();
  using distance =
      detail_product::distance<first, detail::maybe_const<Const, V>...>;
  // A row of numbers can have more of them than a distance can say.
  using number = detail::unsigned_of<distance>;

  parent *parent_ = nullptr;
  all_places places_ = all_places();

  friend cartesian_product_view;
  friend class iterator<!Const>;

  template <size_t... I>
  static constexpr all_places begins(parent &view,
                                     index_sequence<I...> /*all*/) {
    return all_places(ranges::begin(headstart::get<I>(view.bases_))...);
  }
  constexpr explicit iterator(parent &view)
      : parent_(__builtin_addressof(view)),
        places_(iterator::begins(view, all())) {}

  template <size_t I> constexpr auto &base() const noexcept {
    return headstart::get<I>(parent_->bases_);
  }
  template <size_t I> constexpr number size() const {
    return static_cast<number>(ranges::size(base<I>()));
  }
  template <size_t... I>
  constexpr bool is_over(index_sequence<I...> /*some*/) const {
    return ((headstart::get<I>(places_) == ranges::end(base<I>())) || ...);
  }
  template <size_t... I>
  constexpr bool is_at(const iterator &other,
                       index_sequence<I...> /*all*/) const {
    return ((headstart::get<I>(places_) == headstart::get<I>(other.places_)) &&
            ...);
  }
  template <size_t... I>
  constexpr bool has_empty(index_sequence<I...> /*others*/) const {
    return (ranges::empty(base<I + 1>()) || ...);
  }
  /// From the beginning to the end. If one of the other ranges is empty, that
  /// is the same place.
  constexpr iterator at_end() && {
    if (!has_empty(others())) {
      headstart::get<0>(places_) = detail_product::end_of(base<0>());
    }
    return static_cast<iterator &&>(*this);
  }

  /// One step in the range I. Behind its end it begins again, and the range in
  /// front of it takes the step.
  template <size_t I = sizeof...(V)> constexpr void go_on() {
    auto &at = headstart::get<I>(places_);
    ++at;
    if constexpr (I > 0) {
      if (at == ranges::end(base<I>())) {
        at = ranges::begin(base<I>());
        go_on<I - 1>();
      }
    }
  }
  template <size_t I = sizeof...(V)> constexpr void go_back() {
    auto &at = headstart::get<I>(places_);
    if constexpr (I > 0) {
      if (at == ranges::begin(base<I>())) {
        at = detail_product::end_of(base<I>());
        go_back<I - 1>();
      }
    }
    --at;
  }
  /// Whether the first range can go so many steps. It may only be at its end if
  /// all others are at their beginning (may_end).
  constexpr bool can_go(number way, bool is_back, bool may_end) const {
    const auto there = static_cast<number>(headstart::get<0>(places_) -
                                           ranges::begin(base<0>()));
    if (is_back) {
      return way <= there;
    }
    if constexpr (sized_range<first>) {
      const number left = size<0>() - there;
      return way < left || (way == left && may_end);
    } else {
      return true;
    }
  }
  /// Takes whole rounds out of the way through a range, and gives how many. In
  /// that range it is so many steps from the beginning.
  static constexpr number take_rounds(number &way, number round, number there,
                                      bool is_back) {
    const number left = is_back ? there : round - there - 1;
    number rounds = way / round;
    way = way % round;
    if (way > left) {
      // One more round, and back from there by what was too much.
      way = way - round;
      ++rounds;
    }
    return rounds;
  }
  /// So many steps in the range I. Each round through it is one step in the
  /// range in front of it. If that leads out of the first range, this goes
  /// nowhere and says no.
  template <size_t I = sizeof...(V)>
  constexpr bool jump(number way, bool is_back, bool may_end = true) {
    auto &at = headstart::get<I>(places_);
    if constexpr (I == 0) {
      if (!can_go(way, is_back, may_end)) {
        return false;
      }
    } else {
      const number round = size<I>();
      if (round == 0) {
        return false; // Nobody can take a step in there.
      }
      const auto there = static_cast<number>(at - ranges::begin(base<I>()));
      const number rounds = take_rounds(way, round, there, is_back);
      may_end = may_end && there + way == 0;
      // Without a round all ranges between this one and the first one stay.
      const bool goes = rounds == 0 ? jump<0>(0, is_back, may_end)
                                    : jump<I - 1>(rounds, is_back, may_end);
      if (!goes) {
        return false;
      }
    }
    using step = iter_difference_t<tuple_element_t<I, all_places>>;
    at += static_cast<step>(is_back ? number(0) - way : way);
    return true;
  }
  /// Whether a place in one of the ranges comes before another one. How far
  /// they are from each other may be more than a distance can say.
  template <class It> static constexpr bool is_less(const It &a, const It &b) {
    if constexpr (random_access_iterator<It>) {
      return a < b;
    } else {
      return a - b < 0;
    }
  }
  /// -1 if this place comes before another one, 1 if it comes behind it, and 0
  /// if it is the same.
  template <size_t... I>
  constexpr int order(const iterator &other,
                      index_sequence<I...> /*all*/) const {
    int result = 0;
    const auto decides = [&result](const auto &a, const auto &b) {
      result = is_less(a, b) ? -1 : is_less(b, a) ? 1 : 0;
      return result != 0;
    };
    static_cast<void>((
        decides(headstart::get<I>(places_), headstart::get<I>(other.places_)) ||
        ...));
    return result;
  }
  /// Adds the way on to a place in the range I to one through those in front of
  /// it, which is so many rows long.
  template <size_t I>
  constexpr number go_to(number rows, const all_places &last) const {
    const auto &from = headstart::get<I>(places_);
    const auto &to = headstart::get<I>(last);
    const number length = size<I>();
    auto more = static_cast<number>(to - from);
    if (is_less(to, from)) { // Then the last row isn't a whole one.
      more = more + length;
      --rows;
    }
    return headstart::saturating_add(headstart::saturating_mul(rows, length),
                                     more);
  }
  /// How many elements there are from here to a place that doesn't come before
  /// this one, or the largest number if there are more.
  template <class Last, size_t... I>
  constexpr number count_to(const Last &last, const all_places &behind,
                            index_sequence<I...> /*others*/) const {
    auto sum = static_cast<number>(last - headstart::get<0>(places_));
    ((sum = go_to<I + 1>(sum, behind)), ...);
    return sum;
  }
  constexpr number count_to(const iterator &last) const {
    return count_to(headstart::get<0>(last.places_), last.places_, others());
  }
  constexpr number count_to_end() const {
    return count_to(ranges::end(base<0>()), iterator::begins(*parent_, all()),
                    others());
  }

  template <size_t... I>
  constexpr auto show(index_sequence<I...> /*all*/) const {
    return tuple<iter_reference_t<tuple_element_t<I, all_places>>...>(
        *headstart::get<I>(places_)...);
  }
  template <size_t... I>
  constexpr auto move_all(index_sequence<I...> /*all*/) const {
    return tuple<iter_rvalue_reference_t<tuple_element_t<I, all_places>>...>(
        ranges::iter_move(headstart::get<I>(places_))...);
  }
  template <size_t... I>
  constexpr void exchange(const iterator &other,
                          index_sequence<I...> /*all*/) const {
    (ranges::iter_swap(headstart::get<I>(places_),
                       headstart::get<I>(other.places_)),
     ...);
  }

public:
  using value_type = tuple<range_value_t<first>,
                           range_value_t<detail::maybe_const<Const, V>>...>;

  iterator() = default;
  constexpr iterator(iterator<!Const> other)
    requires Const
                 && detail_packs::turn_into<
                        tuple<iterator_t<First>, iterator_t<V>...>, all_places>
      : parent_(other.parent_),
        places_(static_cast<tuple<iterator_t<First>, iterator_t<V>...> &&>(
            other.places_)) {}

  [[nodiscard]] constexpr auto operator*() const { return show(all()); }
  [[nodiscard]] constexpr auto operator[](distance n) const
    requires(strength == level::random_access)
  {
    return *(*this + n);
  }

  using iterator::stepping::operator++;
  using iterator::stepping::operator--;
  constexpr iterator &operator++() {
    go_on();
    return *this;
  }
  constexpr iterator &operator--()
    requires(strength >= level::bidirectional)
  {
    go_back();
    return *this;
  }
  constexpr iterator &operator+=(distance n)
    requires(strength == level::random_access)
  {
    const bool is_back = n < 0;
    const auto way = static_cast<number>(is_back ? detail::opposite(n) : n);
    // A way that is too long for a distance comes out as what is left of 2^64
    // in the other direction.
    if (n != 0 && !jump(way, is_back)) {
      jump(number(0) - way, !is_back);
    }
    return *this;
  }
  constexpr iterator &operator-=(distance n)
    requires(strength == level::random_access)
  {
    return *this += detail::opposite(n);
  }

  [[nodiscard]] friend constexpr bool operator==(const iterator &a,
                                                 const iterator &b)
    requires equality_comparable<iterator_t<first>>
  {
    return a.is_at(b, all());
  }
  [[nodiscard]] friend constexpr bool operator==(const iterator &it,
                                                 default_sentinel_t) {
    return it.is_over(all());
  }
  [[nodiscard]] friend constexpr bool operator<(const iterator &a,
                                                const iterator &b)
    requires(strength == level::random_access)
  {
    return a.order(b, all()) < 0;
  }
#if HEADSTART_SPACESHIP
  template <same_as<iterator> It>
    requires(strength == level::random_access)
  [[nodiscard]] friend constexpr auto operator<=>(const It &a, const It &b)
      -> detail::three_way_of<iter_difference_t<It>, iter_difference_t<It>> {
    return a.order(b, all()) <=> 0;
  }
#endif

  [[nodiscard]] friend constexpr distance operator-(const iterator &a,
                                                    const iterator &b)
    requires detail_product::knows_distance<iterator_t<first>, first,
                                            detail::maybe_const<Const, V>...>
  {
    return static_cast<distance>(
        a.order(b, all()) < 0 ? number(0) - a.count_to(b) : b.count_to(a));
  }
  [[nodiscard]] friend constexpr distance operator-(const iterator &it,
                                                    default_sentinel_t)
    requires detail_product::knows_distance<sentinel_t<first>, first,
                                            detail::maybe_const<Const, V>...>
  {
    return static_cast<distance>(number(0) - it.count_to_end());
  }
  [[nodiscard]] friend constexpr distance operator-(default_sentinel_t,
                                                    const iterator &it)
    requires detail_product::knows_distance<sentinel_t<first>, first,
                                            detail::maybe_const<Const, V>...>
  {
    return static_cast<distance>(it.count_to_end());
  }

  [[nodiscard]] friend constexpr auto iter_move(const iterator &it) noexcept(
      detail_packs::move_quietly<all_places>) {
    return it.move_all(all());
  }
  friend constexpr void
  iter_swap(const iterator &a,
            const iterator &b) noexcept(detail_packs::swap_quietly<all_places>)
    requires detail_packs::can_swap<all_places>
  {
    a.exchange(b, all());
  }
};

namespace views {
namespace detail_product {
struct maker {
  /// Of no range at all there is one combination, with nothing in it.
  template <class None = tuple<>>
  [[nodiscard]] constexpr single_view<None> operator()() const {
    return single_view<None>(None());
  }
  template <class First, class... R>
    requires detail_packs::become_input_views<First> &&
             detail_packs::become_forward_views<R...>
  [[nodiscard]] constexpr auto operator()(First &&first, R &&...others) const {
    return cartesian_product_view<all_t<First>, all_t<R>...>(
        views::all(static_cast<First &&>(first)),
        views::all(static_cast<R &&>(others))...);
  }
};
} // namespace detail_product
/// Each element of the first range with each element of all others:
///
///     for (auto [x, y] : hs::views::cartesian_product(rows, columns)) { ... }
inline constexpr detail_product::maker cartesian_product{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
