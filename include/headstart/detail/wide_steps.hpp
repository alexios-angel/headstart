#ifndef HEADSTART_DETAIL_WIDE_STEPS_HPP
#define HEADSTART_DETAIL_WIDE_STEPS_HPP

#include "iterator_steps.hpp"
#include "range_steps.hpp"
#include "sentinels.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Steps that go several places further at once, for stride and chunk.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {
namespace detail_walk {

/// The number of steps of this width that a distance takes. The last one may
/// be shorter.
template <class T> constexpr T steps_for(T distance, T width) {
  const T whole = distance / width;
  return distance % width > 0 ? static_cast<T>(whole + 1) : whole;
}
template <class R>
constexpr auto size_in_steps(R &base, range_difference_t<R> width) {
  const range_difference_t<R> all = ranges::distance(base);
  return static_cast<detail::unsigned_of<range_difference_t<R>>>(
      detail_walk::steps_for(all, width));
}

/// The base class of an iterator with such steps over the range R. It never
/// goes behind the end, and remembers what the last step missed.
template <class Self, class R, level Level, level Old>
class wide : public over<Self, iterator_t<R>, Level, Old> {
  using above = over<Self, iterator_t<R>, Level, Old>;
  using place = iterator_t<R>;
  using distance = range_difference_t<R>;

protected:
  sentinel_t<R> last = sentinel_t<R>();
  distance width = 0;
  // How far the last step would have gone behind the end.
  distance missing = 0;

  wide()
    requires default_initializable<place>
  = default;
  constexpr wide(place at, sentinel_t<R> stop, distance step, distance beyond)
      : above(static_cast<place &&>(at)),
        last(static_cast<sentinel_t<R> &&>(stop)), width(step),
        missing(beyond) {}

  static constexpr Self begin_of(R &base, distance step) {
    return Self(ranges::begin(base), ranges::end(base), step, 0);
  }
  static constexpr auto end_of(R &base, distance step) {
    if constexpr (common_range<R> && sized_range<R> && forward_range<R>) {
      const distance rest = ranges::distance(base) % step;
      return Self(ranges::end(base), ranges::end(base), step,
                  rest == 0 ? 0 : step - rest);
    } else if constexpr (common_range<R> && !bidirectional_range<R>) {
      return Self(ranges::end(base), ranges::end(base), step, 0);
    } else {
      // The way back couldn't know how long the last step has been.
      return default_sentinel;
    }
  }

public:
  using above::operator++;
  using above::operator--;
  constexpr Self &operator++() {
    missing = ranges::advance(this->current, width, last);
    return static_cast<Self &>(*this);
  }
  constexpr Self &operator--()
    requires(Level >= level::bidirectional)
  {
    ranges::advance(this->current, missing - width);
    missing = 0;
    return static_cast<Self &>(*this);
  }
  constexpr Self &operator+=(distance n)
    requires(Level >= level::random_access)
  {
    if (n > 0) {
      // All but the last step stay in front of the end.
      ranges::advance(this->current, width * (n - 1));
      return ++*this;
    }
    if (n < 0) {
      ranges::advance(this->current, (width * n) + missing);
      missing = 0;
    }
    return static_cast<Self &>(*this);
  }
  constexpr Self &operator-=(distance n)
    requires(Level >= level::random_access)
  {
    return *this += -n;
  }

  [[nodiscard]] friend constexpr bool operator==(const Self &it,
                                                 default_sentinel_t) {
    const wide &at = it;
    return at.current == at.last;
  }
  [[nodiscard]] friend constexpr bool operator<(const Self &a, const Self &b)
    requires(Level >= level::random_access)
  {
    return a.base() < b.base();
  }
#if HEADSTART_SPACESHIP
  template <same_as<Self> It>
    requires(Level >= level::random_access)
  [[nodiscard]] friend constexpr auto operator<=>(const It &a, const It &b)
      -> detail::three_way_of<inner_of<const It>, place> {
    return a.base() <=> b.base();
  }
#endif

  [[nodiscard]] friend constexpr distance operator-(const Self &one,
                                                    const Self &other)
    requires sized_sentinel_for<place, place>
  {
    const wide &a = one;
    const wide &b = other;
    const distance far = a.current - b.current;
    if constexpr (forward_range<R>) {
      return (far + a.missing - b.missing) / a.width;
    } else if (far < 0) {
      return -detail_walk::steps_for(static_cast<distance>(-far), a.width);
    } else {
      return detail_walk::steps_for(far, a.width);
    }
  }
  [[nodiscard]] friend constexpr distance operator-(default_sentinel_t,
                                                    const Self &it)
    requires sized_sentinel_for<sentinel_t<R>, place>
  {
    const wide &at = it;
    return detail_walk::steps_for(static_cast<distance>(at.last - at.current),
                                  at.width);
  }
  [[nodiscard]] friend constexpr distance operator-(const Self &it,
                                                    default_sentinel_t stop)
    requires sized_sentinel_for<sentinel_t<R>, place>
  {
    return -(stop - it);
  }
};

} // namespace detail_walk
} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
