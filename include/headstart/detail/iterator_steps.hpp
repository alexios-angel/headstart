#ifndef HEADSTART_DETAIL_ITERATOR_STEPS_HPP
#define HEADSTART_DETAIL_ITERATOR_STEPS_HPP

#include "inner_iterator.hpp"
#include "iterator_concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The base classes of iterators that are made from others. Such an iterator
/// writes only the steps that are its own. What follows from them, such as
/// it++, it + n, a - b and a > b, comes from here.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {
namespace detail_walk {
using detail::level;

constexpr level weaker(level a, level b) noexcept { return a < b ? a : b; }
/// What an iterator can do that takes the steps of an It. Not every one shows
/// objects in memory, so that this is never more than random access.
template <class It> constexpr level find_strength() noexcept {
  if constexpr (!forward_iterator<It>) {
    return level::input;
  } else if constexpr (!bidirectional_iterator<It>) {
    return level::forward;
  } else if constexpr (!random_access_iterator<It>) {
    return level::bidirectional;
  } else {
    return level::random_access;
  }
}
/// The same for algorithms of C++17, with level::none if they can't use it.
/// They go by the category, which may be weaker than the concept.
template <class It> constexpr level find_old_strength() noexcept {
  return forward_iterator<It>
             ? detail_walk::weaker(detail::find_level<It>::value,
                                   level::random_access)
             : level::none;
}

template <class Self, level Old> struct old_name {
  using iterator_category = detail::std_tag<Old>;
};
template <class Self> struct old_name<Self, level::none> {};

/// The base class of an iterator that has ++, and also --, or += and < if that
/// is what Level promises. Old is the level for algorithms of C++17.
template <class Self, class Difference, level Level, level Old>
struct stepping : old_name<Self, Old> {
  using iterator_concept = detail::std_tag<Level>;
  using difference_type = Difference;

  // A class that has a ++ of its own says `using` for these two.
  constexpr Self operator++(int)
    requires(Level >= level::forward)
  {
    Self old = static_cast<Self &>(*this);
    ++static_cast<Self &>(*this);
    return old;
  }
  constexpr void operator++(int)
    requires(Level < level::forward)
  {
    ++static_cast<Self &>(*this);
  }
  constexpr Self operator--(int)
    requires(Level >= level::bidirectional)
  {
    Self old = static_cast<Self &>(*this);
    --static_cast<Self &>(*this);
    return old;
  }

  [[nodiscard]] friend constexpr Self operator+(Self it, Difference n)
    requires(Level >= level::random_access)
  {
    it += n;
    return it;
  }
  [[nodiscard]] friend constexpr Self operator+(Difference n, Self it)
    requires(Level >= level::random_access)
  {
    it += n;
    return it;
  }
  [[nodiscard]] friend constexpr Self operator-(Self it, Difference n)
    requires(Level >= level::random_access)
  {
    it -= n;
    return it;
  }

  [[nodiscard]] friend constexpr bool operator>(const Self &a, const Self &b)
    requires(Level >= level::random_access)
  {
    return b < a;
  }
  [[nodiscard]] friend constexpr bool operator<=(const Self &a, const Self &b)
    requires(Level >= level::random_access)
  {
    return !(b < a);
  }
  [[nodiscard]] friend constexpr bool operator>=(const Self &a, const Self &b)
    requires(Level >= level::random_access)
  {
    return !(a < b);
  }
};

/// The iterator inside of one.
template <class It>
using inner_of = remove_cvref_t<decltype(declval<It &>().base())>;

/// The base class of an iterator with one of the range below inside.
template <class Self, class Inner, level Level, level Old>
class over : public stepping<Self, iter_difference_t<Inner>, Level, Old> {
protected:
  Inner current = Inner();

  over()
    requires default_initializable<Inner>
  = default;
  constexpr explicit over(Inner inner)
      : current(static_cast<Inner &&>(inner)) {}

public:
  [[nodiscard]] constexpr const Inner &base() const & noexcept {
    return current;
  }
  [[nodiscard]] constexpr Inner base() && {
    return static_cast<Inner &&>(current);
  }
  [[nodiscard]] friend constexpr bool operator==(const Self &a, const Self &b)
    requires equality_comparable<Inner>
  {
    return a.base() == b.base();
  }
};

/// The base class of one that takes the same steps as the one inside.
template <class Self, class Inner, level Level, level Old>
class along : public over<Self, Inner, Level, Old> {
  using above = over<Self, Inner, Level, Old>;
  using distance = iter_difference_t<Inner>;

protected:
  using above::above;

public:
  using above::operator++;
  using above::operator--;
  constexpr Self &operator++() {
    ++this->current;
    return static_cast<Self &>(*this);
  }
  constexpr Self &operator--()
    requires(Level >= level::bidirectional)
  {
    --this->current;
    return static_cast<Self &>(*this);
  }
  constexpr Self &operator+=(distance n)
    requires(Level >= level::random_access)
  {
    this->current += n;
    return static_cast<Self &>(*this);
  }
  constexpr Self &operator-=(distance n)
    requires(Level >= level::random_access)
  {
    this->current -= n;
    return static_cast<Self &>(*this);
  }

  [[nodiscard]] friend constexpr distance operator-(const Self &a,
                                                    const Self &b)
    requires sized_sentinel_for<Inner, Inner>
  {
    return a.base() - b.base();
  }
  [[nodiscard]] friend constexpr bool operator<(const Self &a, const Self &b)
    requires(Level >= level::random_access)
  {
    return a.base() < b.base();
  }
#if HEADSTART_SPACESHIP
  template <convertible_to<Self> From>
    requires(Level >= level::random_access)
  [[nodiscard]] friend constexpr auto operator<=>(const From &a, const Self &b)
      -> detail::three_way_of<inner_of<const From>, Inner> {
    return static_cast<const Self &>(a).base() <=> b.base();
  }
#endif
};

} // namespace detail_walk
} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
