#ifndef HEADSTART_DETAIL_TOGETHER_HPP
#define HEADSTART_DETAIL_TOGETHER_HPP

#include "range_packs.hpp"
#include "tuple_common.hpp"
#include "view_iterator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// An iterator that is at several places at once, for zip and adjacent.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {
namespace detail_walk {

template <class T, class... Others>
constexpr T least(T first, Others... others) noexcept {
  ((first = others < first ? others : first), ...);
  return first;
}
/// The distance that is nearest to nothing. It may be negative.
template <class T, class... Others>
constexpr T nearest(T first, Others... others) noexcept {
  const auto length = [](T n) { return n < 0 ? static_cast<T>(-n) : n; };
  ((first = length(others) < length(first) ? others : first), ...);
  return first;
}

/// The base class of an iterator with several others inside, in a tuple or an
/// array. All of them take the same steps, so the one with the number Which
/// can speak for all. If they can get to different ends, there is none such,
/// and Which is their number.
template <class Self, class Places, class Parts, size_t Which, level Level,
          level Old>
class together;
template <class Self, class Places, size_t... I, size_t Which, level Level,
          level Old>
class together<Self, Places, index_sequence<I...>, Which, Level, Old>
    : public stepping<
          Self, common_type_t<iter_difference_t<tuple_element_t<I, Places>>...>,
          Level, Old> {
  template <size_t N> using place = tuple_element_t<N, Places>;
  template <size_t N> using step = iter_difference_t<place<N>>;
  static constexpr bool in_step = Which < sizeof...(I);

protected:
  using distance = common_type_t<step<I>...>;
  Places places = Places();

  together() = default;
  constexpr explicit together(Places at) : places(static_cast<Places &&>(at)) {}

public:
  [[nodiscard]] constexpr const Places &base() const & noexcept {
    return places;
  }
  [[nodiscard]] constexpr Places base() && {
    return static_cast<Places &&>(places);
  }

  using together::stepping::operator++;
  using together::stepping::operator--;
  constexpr Self &operator++() {
    (static_cast<void>(++headstart::get<I>(places)), ...);
    return static_cast<Self &>(*this);
  }
  constexpr Self &operator--()
    requires(Level >= level::bidirectional)
  {
    (static_cast<void>(--headstart::get<I>(places)), ...);
    return static_cast<Self &>(*this);
  }
  constexpr Self &operator+=(distance n)
    requires(Level >= level::random_access)
  {
    (static_cast<void>(headstart::get<I>(places) += static_cast<step<I>>(n)),
     ...);
    return static_cast<Self &>(*this);
  }
  constexpr Self &operator-=(distance n)
    requires(Level >= level::random_access)
  {
    (static_cast<void>(headstart::get<I>(places) -= static_cast<step<I>>(n)),
     ...);
    return static_cast<Self &>(*this);
  }

  [[nodiscard]] friend constexpr bool operator==(const Self &one,
                                                 const Self &other)
    requires detail_packs::can_be_equal<Places>
  {
    const together &a = one;
    const together &b = other;
    if constexpr (in_step) {
      return headstart::get<Which>(a.places) == headstart::get<Which>(b.places);
    } else {
      return ((headstart::get<I>(a.places) == headstart::get<I>(b.places)) ||
              ...);
    }
  }
  [[nodiscard]] friend constexpr bool operator<(const Self &one,
                                                const Self &other)
    requires(Level >= level::random_access)
  {
    const together &a = one;
    const together &b = other;
    return headstart::get<Which>(a.places) < headstart::get<Which>(b.places);
  }
#if HEADSTART_SPACESHIP
  template <same_as<Self> It>
    requires(Level >= level::random_access)
  [[nodiscard]] friend constexpr auto operator<=>(const It &one,
                                                  const It &other)
      -> detail::three_way_of<tuple_element_t<Which, inner_of<const It>>,
                              tuple_element_t<Which, inner_of<const It>>> {
    const together &a = one;
    const together &b = other;
    return headstart::get<Which>(a.places) <=> headstart::get<Which>(b.places);
  }
#endif

  [[nodiscard]] friend constexpr distance operator-(const Self &one,
                                                    const Self &other)
    requires detail_packs::measure<Places, Places>
  {
    const together &a = one;
    const together &b = other;
    if constexpr (in_step) {
      return headstart::get<Which>(a.places) - headstart::get<Which>(b.places);
    } else {
      return detail_walk::nearest(static_cast<distance>(
          headstart::get<I>(a.places) - headstart::get<I>(b.places))...);
    }
  }
};

/// The base class of one that gives a tuple of all elements that it is at.
template <class Self, class Places, class Parts, size_t Which, level Level,
          level Old>
class shown_together;
template <class Self, class Places, size_t... I, size_t Which, level Level,
          level Old>
class shown_together<Self, Places, index_sequence<I...>, Which, Level, Old>
    : public together<Self, Places, index_sequence<I...>, Which, Level, Old> {
  using above = together<Self, Places, index_sequence<I...>, Which, Level, Old>;
  template <size_t N> using place = tuple_element_t<N, Places>;

  static constexpr const Places &all_of(const shown_together &it) noexcept {
    return it.places;
  }

protected:
  using above::above;

public:
  using value_type = tuple<iter_value_t<tuple_element_t<I, Places>>...>;

  [[nodiscard]] constexpr auto operator*() const {
    return tuple<iter_reference_t<place<I>>...>(
        *headstart::get<I>(this->places)...);
  }
  [[nodiscard]] constexpr auto operator[](typename above::distance n) const
    requires(Level >= level::random_access)
  {
    return tuple<iter_reference_t<place<I>>...>(headstart::get<I>(
        this->places)[static_cast<iter_difference_t<place<I>>>(n)]...);
  }

  [[nodiscard]] friend constexpr auto
  iter_move(const Self &it) noexcept(detail_packs::move_quietly<Places>) {
    return tuple<iter_rvalue_reference_t<tuple_element_t<I, Places>>...>(
        ranges::iter_move(headstart::get<I>(all_of(it)))...);
  }
  friend constexpr void
  iter_swap(const Self &a,
            const Self &b) noexcept(detail_packs::swap_quietly<Places>)
    requires detail_packs::can_swap<Places>
  {
    (ranges::iter_swap(headstart::get<I>(all_of(a)),
                       headstart::get<I>(all_of(b))),
     ...);
  }
};

/// The end of a view of several ranges, if it isn't an iterator. It is reached
/// as soon as one of the ranges is at its own end. It and Other are as for
/// end_along, S are the ends.
template <class It, class Other, bool Const, class Parts, class... S>
class ends_together;
template <class It, class Other, bool Const, size_t... I, class... S>
class ends_together<It, Other, Const, index_sequence<I...>, S...> {
  tuple<S...> ends_ = tuple<S...>();

  template <class, class, bool, class, class...> friend class ends_together;

public:
  ends_together() = default;
  constexpr explicit ends_together(tuple<S...> ends)
      : ends_(static_cast<tuple<S...> &&>(ends)) {}
  template <class... From>
    requires Const && detail_packs::turn_into<tuple<From...>, tuple<S...>>
  constexpr ends_together(
      ends_together<Other, It, !Const, index_sequence<I...>, From...> other)
      : ends_(static_cast<tuple<From...> &&>(other.ends_)) {}

  [[nodiscard]] constexpr const tuple<S...> &base() const noexcept {
    return ends_;
  }

  template <one_of<It, Other> Any>
    requires detail_packs::are_ends_of<tuple<S...>, inner_of<Any>>
  [[nodiscard]] friend constexpr bool operator==(const Any &it,
                                                 const ends_together &last) {
    return ((headstart::get<I>(it.base()) == headstart::get<I>(last.ends_)) ||
            ...);
  }
  template <one_of<It, Other> Any>
    requires detail_packs::measure<tuple<S...>, inner_of<Any>>
  [[nodiscard]] friend constexpr auto operator-(const Any &it,
                                                const ends_together &last) {
    return detail_walk::nearest(static_cast<iter_difference_t<Any>>(
        headstart::get<I>(it.base()) - headstart::get<I>(last.ends_))...);
  }
  template <one_of<It, Other> Any>
    requires detail_packs::measure<tuple<S...>, inner_of<Any>>
  [[nodiscard]] friend constexpr auto operator-(const ends_together &last,
                                                const Any &it) {
    return static_cast<iter_difference_t<Any>>(-(it - last));
  }
};

} // namespace detail_walk
} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
