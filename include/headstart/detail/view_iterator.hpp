#ifndef HEADSTART_DETAIL_VIEW_ITERATOR_HPP
#define HEADSTART_DETAIL_VIEW_ITERATOR_HPP

#include "inner_iterator.hpp"
#include "range_concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What the iterators of views share. Such an iterator writes only the steps
/// that are its own. What follows from them, such as it++, it + n, a - b and
/// a > b, comes from one of the base classes here.
///
/// The iterators are classes inside of their views. So nobody looks for their
/// operators where the types of the elements come from.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {
template <bool Const, class T>
using maybe_const = conditional_t<Const, const T, T>;
} // namespace detail

namespace ranges {
namespace detail_walk {
using detail::level;

constexpr level weaker(level a, level b) noexcept { return a < b ? a : b; }
/// What the iterators of a range can do. An iterator of a view gives no object
/// in memory, or not the next one, so that it is never more than random.
template <class R> constexpr level find_strength() noexcept {
  if constexpr (!forward_range<R>) {
    return level::input;
  } else if constexpr (!bidirectional_range<R>) {
    return level::forward;
  } else if constexpr (!random_access_range<R>) {
    return level::bidirectional;
  } else {
    return level::random_access;
  }
}
template <class R>
inline constexpr level strength = detail_walk::find_strength<R>();
/// The same for algorithms of C++17, with level::none if they can't use it.
/// They go by the category, which may be weaker than the concept.
template <class R>
inline constexpr level old_strength =
    forward_range<R>
        ? weaker(detail::find_level<iterator_t<R>>::value, level::random_access)
        : level::none;
/// And for a view that gives a Result for each element. An algorithm of C++17
/// wants objects behind an iterator, unless it reads each of them only once.
template <class R, class Result>
inline constexpr level strength_of_results =
    is_reference_v<Result> ? old_strength<R>
                           : weaker(old_strength<R>, level::input);

/// Whether an iterator can be asked for a member of its element.
template <class It>
concept has_arrow =
    input_iterator<It> &&
    (detail::is_plain_pointer<It> || requires(It it) { it.operator->(); });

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

template <class T, class A, class B>
concept one_of = same_as<T, A> || same_as<T, B>;
/// The end of such a view, for ranges whose end isn't an iterator. It is
/// compared with the iterators It of the view and Other of the constant view,
/// or the other way round. Other is void if the view can't be constant.
template <class It, class Other, bool Const, class S> class end_along {
  S end_ = S();

  template <class, class, bool, class> friend class end_along;

public:
  end_along() = default;
  constexpr explicit end_along(S end) : end_(static_cast<S &&>(end)) {}
  template <class From>
    requires Const && convertible_to<From, S>
  constexpr end_along(end_along<Other, It, !Const, From> other)
      : end_(static_cast<From &&>(other.end_)) {}

  [[nodiscard]] constexpr S base() const { return end_; }

  template <one_of<It, Other> Any>
    requires sentinel_for<S, inner_of<Any>>
  [[nodiscard]] friend constexpr bool operator==(const Any &it,
                                                 const end_along &last) {
    return it.base() == last.end_;
  }
  template <one_of<It, Other> Any>
    requires sized_sentinel_for<S, inner_of<Any>>
  [[nodiscard]] friend constexpr auto operator-(const Any &it,
                                                const end_along &last) {
    return it.base() - last.end_;
  }
  template <one_of<It, Other> Any>
    requires sized_sentinel_for<S, inner_of<Any>>
  [[nodiscard]] friend constexpr auto operator-(const end_along &last,
                                                const Any &it) {
    return last.end_ - it.base();
  }
};

} // namespace detail_walk
} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
