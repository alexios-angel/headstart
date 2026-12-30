#ifndef HEADSTART_DETAIL_EMPTY_VIEW_HPP
#define HEADSTART_DETAIL_EMPTY_VIEW_HPP

#include "view_interface.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A view of nothing: views::empty<int>.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// A view that never has an element.
template <class T>
  requires detail::is_object<T>
class empty_view : public view_interface<empty_view<T>> {
public:
  [[nodiscard]] static constexpr T *begin() noexcept { return nullptr; }
  [[nodiscard]] static constexpr T *end() noexcept { return nullptr; }
  [[nodiscard]] static constexpr T *data() noexcept { return nullptr; }
  [[nodiscard]] static constexpr size_t size() noexcept { return 0; }
  [[nodiscard]] static constexpr bool empty() noexcept { return true; }
};
template <class T>
inline constexpr bool enable_borrowed_range<empty_view<T>> = true;

namespace views {
/// No elements, for a function that wants a range of T.
template <class T>
  requires detail::is_object<T>
inline constexpr empty_view<T> empty{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
