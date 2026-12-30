#ifndef HEADSTART_DETAIL_SINGLE_VIEW_HPP
#define HEADSTART_DETAIL_SINGLE_VIEW_HPP

#include "movable_box.hpp"
#include "view_interface.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A view of one value, which it keeps: views::single.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// One value as a range.
template <move_constructible T>
  requires detail::is_object<T>
class single_view : public view_interface<single_view<T>> {
  HEADSTART_NO_UNIQUE_ADDRESS detail::movable_box<T> kept_;

public:
  single_view()
    requires default_initializable<T>
  = default;
  constexpr explicit single_view(const T &value)
    requires copy_constructible<T>
      : kept_(in_place, value) {}
  constexpr explicit single_view(T &&value)
      : kept_(in_place, static_cast<T &&>(value)) {}
  template <class... Args>
    requires constructible_from<T, Args...>
  constexpr explicit single_view(in_place_t /*tag*/, Args &&...args)
      : kept_(in_place, static_cast<Args &&>(args)...) {}

  [[nodiscard]] constexpr T *begin() noexcept { return data(); }
  [[nodiscard]] constexpr const T *begin() const noexcept { return data(); }
  [[nodiscard]] constexpr T *end() noexcept { return data() + 1; }
  [[nodiscard]] constexpr const T *end() const noexcept { return data() + 1; }
  [[nodiscard]] constexpr T *data() noexcept {
    return __builtin_addressof(*kept_);
  }
  [[nodiscard]] constexpr const T *data() const noexcept {
    return __builtin_addressof(*kept_);
  }
  [[nodiscard]] static constexpr size_t size() noexcept { return 1; }
  [[nodiscard]] static constexpr bool empty() noexcept { return false; }
};
template <class T> single_view(T) -> single_view<T>;

namespace views {
namespace detail_single {
struct factory {
  template <class T>
    requires constructible_from<decay_t<T>, T>
  [[nodiscard]] constexpr auto operator()(T &&value) const
      noexcept(is_nothrow_constructible_v<decay_t<T>, T>)
          -> single_view<decay_t<T>> {
    return single_view<decay_t<T>>(static_cast<T &&>(value));
  }
};
} // namespace detail_single
/// One value, for a function that wants a range.
inline constexpr detail_single::factory single{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
