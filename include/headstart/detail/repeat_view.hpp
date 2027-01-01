#ifndef HEADSTART_DETAIL_REPEAT_VIEW_HPP
#define HEADSTART_DETAIL_REPEAT_VIEW_HPP

#include "iota_view.hpp"
#include "movable_box.hpp"
#include "pair.hpp"
#include "view_part.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// One value many times: views::repeat.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_repeat {
/// Whether a type can count how often there is a value.
template <class Bound>
concept counts = detail::is_integer<Bound> && !same_as<Bound, bool>;
} // namespace detail_repeat

/// Shows the same value so many times, or without an end. It keeps the value.
template <move_constructible T, semiregular Bound = unreachable_sentinel_t>
  requires detail::is_object<T> && same_as<T, remove_cv_t<T>> &&
           (detail_repeat::counts<Bound> ||
            same_as<Bound, unreachable_sentinel_t>)
class repeat_view : public view_interface<repeat_view<T, Bound>> {
  class iterator;
  static constexpr bool has_end = detail_repeat::counts<Bound>;
  using index = conditional_t<has_end, Bound, ptrdiff_t>;
  using distance = conditional_t<signed_integral<index>, index,
                                 detail_iota::distance<index>>;

  HEADSTART_NO_UNIQUE_ADDRESS detail::movable_box<T> value_;
  HEADSTART_NO_UNIQUE_ADDRESS Bound bound_ = Bound();

  friend detail_view::part_of<repeat_view>;

  template <class ValueArgs, class BoundArgs, size_t... I, size_t... J>
  constexpr repeat_view(ValueArgs &value, BoundArgs &bound,
                        index_sequence<I...> /*parts*/,
                        index_sequence<J...> /*parts*/)
      : value_(in_place, get<I>(static_cast<ValueArgs &&>(value))...),
        bound_(get<J>(static_cast<BoundArgs &&>(bound))...) {}

  static constexpr bool is_a_count([[maybe_unused]] const Bound &bound) {
    if constexpr (has_end) {
      return bound >= 0;
    } else {
      return true;
    }
  }

public:
  repeat_view()
    requires default_initializable<T>
  = default;
  constexpr explicit repeat_view(const T &value, Bound bound = Bound())
    requires copy_constructible<T>
      : value_(in_place, value), bound_(bound) {
    HEADSTART_EXPECT(is_a_count(bound), "views::repeat of less than nothing");
  }
  constexpr explicit repeat_view(T &&value, Bound bound = Bound())
      : value_(in_place, static_cast<T &&>(value)), bound_(bound) {
    HEADSTART_EXPECT(is_a_count(bound), "views::repeat of less than nothing");
  }
  /// The value and the bound are made from the arguments in the tuples.
  template <class... ValueArgs, class... BoundArgs>
    requires constructible_from<T, ValueArgs...> &&
             constructible_from<Bound, BoundArgs...>
  constexpr explicit repeat_view(
      piecewise_construct_t /*tag*/, tuple<ValueArgs...> value,
      tuple<BoundArgs...> bound = tuple<BoundArgs...>{})
      : repeat_view(value, bound, index_sequence_for<ValueArgs...>(),
                    index_sequence_for<BoundArgs...>()) {}

  [[nodiscard]] constexpr iterator begin() const {
    return iterator(headstart::addressof(*value_));
  }
  [[nodiscard]] constexpr iterator end() const
    requires has_end
  {
    return iterator(headstart::addressof(*value_), bound_);
  }
  [[nodiscard]] constexpr unreachable_sentinel_t end() const noexcept
    requires(!has_end)
  {
    return unreachable_sentinel;
  }
  [[nodiscard]] constexpr auto size() const
    requires has_end
  {
    return static_cast<detail::unsigned_of<Bound>>(bound_);
  }
};
template <class T, class Bound = unreachable_sentinel_t>
repeat_view(T, Bound = Bound()) -> repeat_view<T, Bound>;

template <move_constructible T, semiregular Bound>
  requires detail::is_object<T> && same_as<T, remove_cv_t<T>> &&
           (detail_repeat::counts<Bound> ||
            same_as<Bound, unreachable_sentinel_t>)
class repeat_view<T, Bound>::iterator
    : public detail_walk::stepping<iterator, distance,
                                   detail::level::random_access,
                                   detail::level::random_access> {
  const T *value_ = nullptr;
  index at_ = index();

  friend repeat_view;
  constexpr explicit iterator(const T *value, index at = index())
      : value_(value), at_(at) {}

public:
  using value_type = T;
  using difference_type = distance;

  iterator() = default;

  [[nodiscard]] constexpr const T &operator*() const noexcept {
    return *value_;
  }
  [[nodiscard]] constexpr const T &operator[](distance /*n*/) const noexcept {
    return *value_;
  }

  using iterator::stepping::operator++;
  using iterator::stepping::operator--;
  constexpr iterator &operator++() {
    ++at_;
    return *this;
  }
  constexpr iterator &operator--() {
    --at_;
    return *this;
  }
  constexpr iterator &operator+=(distance n) {
    at_ = detail_iota::step(at_, static_cast<detail_iota::distance<index>>(n));
    return *this;
  }
  constexpr iterator &operator-=(distance n) {
    at_ = detail_iota::step(at_, static_cast<detail_iota::distance<index>>(-n));
    return *this;
  }

  // A friend of this class can't name the private distance of the view. A place
  // that is too far for a distance has a negative number in a part of a view,
  // so all of these count without a sign.
  [[nodiscard]] friend constexpr difference_type operator-(const iterator &a,
                                                           const iterator &b) {
    return static_cast<difference_type>(
        detail::as_length(static_cast<difference_type>(a.at_)) -
        detail::as_length(static_cast<difference_type>(b.at_)));
  }
  [[nodiscard]] friend constexpr bool operator==(const iterator &a,
                                                 const iterator &b) {
    return a.at_ == b.at_;
  }
  [[nodiscard]] friend constexpr bool operator<(const iterator &a,
                                                const iterator &b) {
    return detail::as_length(a.at_) < detail::as_length(b.at_);
  }
#if HEADSTART_SPACESHIP
  template <same_as<iterator> It>
  [[nodiscard]] friend constexpr auto operator<=>(const It &a, const It &b)
      -> detail::three_way_of<index, index> {
    return detail::as_length(a.at_) <=> detail::as_length(b.at_);
  }
#endif
};

namespace detail_view {
/// A part of the same value many times is the same value less often.
template <class T, class Bound> struct part_of<repeat_view<T, Bound>> {
  using view_type = repeat_view<T, Bound>;
  using distance = range_difference_t<view_type>;
  static constexpr bool has_end = sized_range<view_type>;

  [[nodiscard]] static constexpr repeat_view<T, distance>
  first(const view_type &view, distance n) {
    if constexpr (has_end) {
      n = detail_view::at_most(view, n);
    }
    return repeat_view<T, distance>(*view.value_, n);
  }
  [[nodiscard]] static constexpr auto rest(const view_type &view, distance n) {
    if constexpr (has_end) {
      return repeat_view<T, distance>(
          *view.value_, ranges::distance(view) - detail_view::at_most(view, n));
    } else {
      return view;
    }
  }
};
} // namespace detail_view

namespace views {
namespace detail_repeat {
struct maker {
  template <class T>
  [[nodiscard]] constexpr auto operator()(T &&value) const
      -> repeat_view<decay_t<T>> {
    return repeat_view<decay_t<T>>(static_cast<T &&>(value));
  }
  template <class T, class Bound>
  [[nodiscard]] constexpr auto operator()(T &&value, Bound &&bound) const
      -> repeat_view<decay_t<T>, decay_t<Bound>> {
    return repeat_view<decay_t<T>, decay_t<Bound>>(
        static_cast<T &&>(value), static_cast<Bound &&>(bound));
  }
};
} // namespace detail_repeat
/// The same value again and again, or so many times:
///
///     for (int n : hs::views::repeat(7, 3)) { ... } // 7, 7 and 7
inline constexpr detail_repeat::maker repeat{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
