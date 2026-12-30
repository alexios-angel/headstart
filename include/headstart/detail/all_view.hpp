#ifndef HEADSTART_DETAIL_ALL_VIEW_HPP
#define HEADSTART_DETAIL_ALL_VIEW_HPP

#include "range_adaptor.hpp"
#include "view_interface.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A whole range as a view: ranges::ref_view, ranges::owning_view and
/// views::all. Every other view begins with this.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_view {
/// Whether a view has the same iterators when it is constant, so that one
/// begin() is enough for both.
template <class V>
concept simple =
    range<const V> && same_as<iterator_t<V>, iterator_t<const V>> &&
    same_as<sentinel_t<V>, sentinel_t<const V>>;
} // namespace detail_view

/// Looks at a range that lives somewhere else.
template <range R>
  requires detail::is_object<R>
class ref_view : public view_interface<ref_view<R>> {
  R *range_;

  static void take(R &);
  static void take(R &&) = delete;

public:
  /// Takes no temporary, because that would soon be gone.
  template <detail::different_from<ref_view> T>
    requires convertible_to<T, R &> && requires { take(declval<T>()); }
  constexpr ref_view(T &&range) noexcept(
      noexcept(static_cast<R &>(declval<T>())))
      : range_(
            headstart::addressof(static_cast<R &>(static_cast<T &&>(range)))) {}

  [[nodiscard]] constexpr R &base() const { return *range_; }
  [[nodiscard]] constexpr iterator_t<R> begin() const {
    return ranges::begin(*range_);
  }
  [[nodiscard]] constexpr sentinel_t<R> end() const {
    return ranges::end(*range_);
  }
  [[nodiscard]] constexpr bool empty() const
    requires requires(R &range) { ranges::empty(range); }
  {
    return ranges::empty(*range_);
  }
  [[nodiscard]] constexpr auto size() const
    requires sized_range<R>
  {
    return ranges::size(*range_);
  }
  [[nodiscard]] constexpr auto data() const
    requires contiguous_range<R>
  {
    return ranges::data(*range_);
  }
};
template <class R> ref_view(R &) -> ref_view<R>;
template <class R>
inline constexpr bool enable_borrowed_range<ref_view<R>> = true;

/// Keeps a range that would be gone otherwise. It can be moved, but not copied,
/// because a copy of a view has to be cheap.
template <range R>
  requires movable<R> && (!detail_view::is_list<R>)
class owning_view : public view_interface<owning_view<R>> {
  R range_ = R();

public:
  owning_view()
    requires default_initializable<R>
  = default;
  constexpr owning_view(R &&range) noexcept(is_nothrow_constructible_v<R, R>)
      : range_(static_cast<R &&>(range)) {}
  owning_view(owning_view &&) = default;
  owning_view &operator=(owning_view &&) = default;
  owning_view(const owning_view &) = delete;
  owning_view &operator=(const owning_view &) = delete;
  ~owning_view() = default;

  [[nodiscard]] constexpr R &base() & noexcept { return range_; }
  [[nodiscard]] constexpr const R &base() const & noexcept { return range_; }
  [[nodiscard]] constexpr R &&base() && noexcept {
    return static_cast<R &&>(range_);
  }
  [[nodiscard]] constexpr const R &&base() const && noexcept {
    return static_cast<const R &&>(range_);
  }

  [[nodiscard]] constexpr iterator_t<R> begin() {
    return ranges::begin(range_);
  }
  [[nodiscard]] constexpr sentinel_t<R> end() { return ranges::end(range_); }
  [[nodiscard]] constexpr auto begin() const
    requires range<const R>
  {
    return ranges::begin(range_);
  }
  [[nodiscard]] constexpr auto end() const
    requires range<const R>
  {
    return ranges::end(range_);
  }

  [[nodiscard]] constexpr bool empty()
    requires requires(R &range) { ranges::empty(range); }
  {
    return ranges::empty(range_);
  }
  [[nodiscard]] constexpr bool empty() const
    requires requires(const R &range) { ranges::empty(range); }
  {
    return ranges::empty(range_);
  }
  [[nodiscard]] constexpr auto size()
    requires sized_range<R>
  {
    return ranges::size(range_);
  }
  [[nodiscard]] constexpr auto size() const
    requires sized_range<const R>
  {
    return ranges::size(range_);
  }
  [[nodiscard]] constexpr auto data()
    requires contiguous_range<R>
  {
    return ranges::data(range_);
  }
  [[nodiscard]] constexpr auto data() const
    requires contiguous_range<const R>
  {
    return ranges::data(range_);
  }
};
template <class R>
inline constexpr bool enable_borrowed_range<owning_view<R>> =
    enable_borrowed_range<R>;

namespace views {
namespace detail_all {
/// The kind of view that shows all of a range: one that keeps it, one that
/// looks at it, or the range itself if it is a view already.
template <viewable_range R> struct kind {
  using type = owning_view<remove_reference_t<R>>;
};
template <viewable_range R>
  requires(is_lvalue_reference_v<R> && !view<remove_cvref_t<R>>)
struct kind<R> {
  using type = ref_view<remove_reference_t<R>>;
};
template <viewable_range R>
  requires view<remove_cvref_t<R>>
struct kind<R> {
  using type = remove_cvref_t<R>;
};

struct adaptor : range_adaptor_closure<adaptor> {
  template <viewable_range R>
  [[nodiscard]] constexpr auto operator()(R &&range) const
      noexcept(is_nothrow_constructible_v<typename kind<R>::type, R>) ->
      typename kind<R>::type {
    return typename kind<R>::type(static_cast<R &&>(range));
  }
};
} // namespace detail_all
/// views::all(range) is a view of all its elements. Whoever writes a view of
/// their own calls it for the range they are given.
inline constexpr detail_all::adaptor all{};
template <viewable_range R> using all_t = typename detail_all::kind<R>::type;
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
