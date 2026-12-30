#ifndef HEADSTART_DETAIL_TRANSFORM_VIEW_HPP
#define HEADSTART_DETAIL_TRANSFORM_VIEW_HPP

#include "all_view.hpp"
#include "invoke.hpp"
#include "movable_box.hpp"
#include "view_iterator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What a function makes of each element: views::transform.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {
namespace detail_transform {
/// A function for the elements of a range that gives something.
template <class F, class R>
concept maps =
    regular_invocable<F &, range_reference_t<R>> &&
    detail::has_reference<invoke_result_t<F &, range_reference_t<R>>>;

/// An algorithm of C++17 wants objects behind an iterator, unless it reads each
/// of them only once.
template <class R, class Result>
inline constexpr detail::level old_strength =
    is_reference_v<Result> ? detail_walk::old_strength<R>
                           : detail_walk::weaker(detail_walk::old_strength<R>,
                                                 detail::level::input);
} // namespace detail_transform

/// What a function gives for each element of a range. It is called whenever
/// somebody looks at an element, and not before.
template <input_range V, move_constructible F>
  requires view<V> && detail::is_object<F> && detail_transform::maps<F, V>
class transform_view : public view_interface<transform_view<V, F>> {
  template <bool Const> class iterator;
  template <bool Const>
  using sentinel = detail_walk::end_along<
      iterator<Const>,
      conditional_t<range<const V> && detail_transform::maps<const F, const V>,
                    iterator<!Const>, void>,
      Const, sentinel_t<detail::maybe_const<Const, V>>>;

  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();
  HEADSTART_NO_UNIQUE_ADDRESS detail::movable_box<F> function_;

public:
  transform_view()
    requires default_initializable<V> && default_initializable<F>
  = default;
  constexpr explicit transform_view(V base, F function)
      : base_(static_cast<V &&>(base)),
        function_(in_place, static_cast<F &&>(function)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr iterator<false> begin() {
    return iterator<false>(*this, ranges::begin(base_));
  }
  [[nodiscard]] constexpr iterator<true> begin() const
    requires range<const V> && detail_transform::maps<const F, const V>
  {
    return iterator<true>(*this, ranges::begin(base_));
  }
  [[nodiscard]] constexpr auto end() {
    if constexpr (common_range<V>) {
      return iterator<false>(*this, ranges::end(base_));
    } else {
      return sentinel<false>(ranges::end(base_));
    }
  }
  [[nodiscard]] constexpr auto end() const
    requires range<const V> && detail_transform::maps<const F, const V>
  {
    if constexpr (common_range<const V>) {
      return iterator<true>(*this, ranges::end(base_));
    } else {
      return sentinel<true>(ranges::end(base_));
    }
  }

  [[nodiscard]] constexpr auto size()
    requires sized_range<V>
  {
    return ranges::size(base_);
  }
  [[nodiscard]] constexpr auto size() const
    requires sized_range<const V>
  {
    return ranges::size(base_);
  }
};
template <class R, class F>
transform_view(R &&, F) -> transform_view<views::all_t<R>, F>;

template <input_range V, move_constructible F>
  requires view<V> && detail::is_object<F> && detail_transform::maps<F, V>
template <bool Const>
class transform_view<V, F>::iterator
    : public detail_walk::along<
          iterator<Const>, iterator_t<detail::maybe_const<Const, V>>,
          detail_walk::strength<detail::maybe_const<Const, V>>,
          detail_transform::old_strength<
              detail::maybe_const<Const, V>,
              invoke_result_t<
                  detail::maybe_const<Const, F> &,
                  range_reference_t<detail::maybe_const<Const, V>>>>> {
  using parent = detail::maybe_const<Const, transform_view>;
  using below = detail::maybe_const<Const, V>;
  parent *parent_ = nullptr;

  friend class iterator<!Const>;

public:
  using value_type =
      remove_cvref_t<invoke_result_t<detail::maybe_const<Const, F> &,
                                     range_reference_t<below>>>;

  iterator()
    requires default_initializable<iterator_t<below>>
  = default;
  constexpr iterator(parent &view, iterator_t<below> inner)
      : iterator::along(static_cast<iterator_t<below> &&>(inner)),
        parent_(__builtin_addressof(view)) {}
  constexpr iterator(iterator<!Const> other)
    requires Const && convertible_to<iterator_t<V>, iterator_t<below>>
      : iterator::along(static_cast<iterator_t<V> &&>(other.current)),
        parent_(other.parent_) {}

  [[nodiscard]] constexpr decltype(auto) operator*() const
      noexcept(noexcept(detail::invoke(*parent_->function_, *this->current))) {
    return detail::invoke(*parent_->function_, *this->current);
  }
  [[nodiscard]] constexpr decltype(auto)
  operator[](range_difference_t<below> n) const
    requires random_access_range<below>
  {
    return detail::invoke(*parent_->function_, this->current[n]);
  }
};

namespace views {
namespace detail_transform {
struct adaptor : detail_pipe::takes_argument<adaptor> {
  using detail_pipe::takes_argument<adaptor>::operator();
  template <viewable_range R, class F>
    requires constructible_from<decay_t<F>, F>
  [[nodiscard]] constexpr auto operator()(R &&range, F &&function) const
      -> transform_view<all_t<R>, decay_t<F>> {
    return transform_view<all_t<R>, decay_t<F>>(
        views::all(static_cast<R &&>(range)), static_cast<F &&>(function));
  }
};
} // namespace detail_transform
/// What a function gives for each element:
///
///     for (int n : words | hs::views::transform(&word::length)) { ... }
inline constexpr detail_transform::adaptor transform{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
