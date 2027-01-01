#ifndef HEADSTART_DETAIL_AS_CONST_VIEW_HPP
#define HEADSTART_DETAIL_AS_CONST_VIEW_HPP

#include "all_view.hpp"
#include "const_ends.hpp"
#include "empty_view.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The same elements, but only to read them: views::as_const.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// Shows the elements of another view, and nobody can change them through it.
template <view V>
  requires input_range<V>
class as_const_view : public view_interface<as_const_view<V>> {
  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();

public:
  as_const_view()
    requires default_initializable<V>
  = default;
  constexpr explicit as_const_view(V base) : base_(static_cast<V &&>(base)) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  [[nodiscard]] constexpr auto begin()
    requires(!detail_view::simple<V>)
  {
    return ranges::cbegin(base_);
  }
  [[nodiscard]] constexpr auto begin() const
    requires range<const V>
  {
    return ranges::cbegin(base_);
  }
  [[nodiscard]] constexpr auto end()
    requires(!detail_view::simple<V>)
  {
    return ranges::cend(base_);
  }
  [[nodiscard]] constexpr auto end() const
    requires range<const V>
  {
    return ranges::cend(base_);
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
template <class R> as_const_view(R &&) -> as_const_view<views::all_t<R>>;
template <class V>
inline constexpr bool enable_borrowed_range<as_const_view<V>> =
    enable_borrowed_range<V>;

namespace views {
namespace detail_as_const {
/// Some views can show their elements as const by themselves.
template <class V> struct simpler {};
template <class T> struct simpler<empty_view<T>> {
  static constexpr empty_view<const T> of(empty_view<T>) { return {}; }
};
template <class T, size_t Extent> struct simpler<span<T, Extent>> {
  static constexpr span<const T, Extent> of(span<T, Extent> row) { return row; }
};
template <class R>
  requires constant_range<const R>
struct simpler<ref_view<R>> {
  static constexpr ref_view<const R> of(ref_view<R> from) {
    return ref_view<const R>(from.base());
  }
};
template <class V>
concept gets_simpler = requires(V view) { simpler<V>::of(view); };

struct adaptor : range_adaptor_closure<adaptor> {
  template <viewable_range R>
    requires input_range<R>
  [[nodiscard]] constexpr auto operator()(R &&range) const {
    using bare = remove_cvref_t<R>;
    if constexpr (constant_range<all_t<R>>) {
      return views::all(static_cast<R &&>(range));
    } else if constexpr (gets_simpler<bare>) {
      return simpler<bare>::of(range);
    } else if constexpr (is_lvalue_reference_v<R> &&
                         constant_range<const bare> && !view<bare>) {
      return ref_view<const bare>(range);
    } else {
      return as_const_view<all_t<R>>(views::all(static_cast<R &&>(range)));
    }
  }
};
} // namespace detail_as_const
/// The same elements, but nobody can change them.
inline constexpr detail_as_const::adaptor as_const{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
