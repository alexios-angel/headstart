#ifndef HEADSTART_DETAIL_VIEW_ITERATOR_HPP
#define HEADSTART_DETAIL_VIEW_ITERATOR_HPP

#include "iterator_steps.hpp"
#include "range_concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What the iterators of views share: how much they can do, and where they end.
/// Their base classes are in iterator_steps.hpp.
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
