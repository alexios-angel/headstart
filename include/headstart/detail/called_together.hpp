#ifndef HEADSTART_DETAIL_CALLED_TOGETHER_HPP
#define HEADSTART_DETAIL_CALLED_TOGETHER_HPP

#include "invoke.hpp"
#include "movable_box.hpp"
#include "together.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// An iterator that is at several places and gives what a function makes of
/// their elements, for zip_transform and adjacent_transform.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {
namespace detail_walk {

template <class F, class... T>
concept calls_with = regular_invocable<F &, T...> &&
                     detail::has_reference<invoke_result_t<F &, T...>>;

/// The base class of such an iterator. The function is in the view.
template <class Self, class Places, class Parts, size_t Which, level Level,
          level Old, class F>
class called_together;
template <class Self, class Places, size_t... I, size_t Which, level Level,
          level Old, class F>
class called_together<Self, Places, index_sequence<I...>, Which, Level, Old, F>
    : public together<Self, Places, index_sequence<I...>, Which, Level, Old> {
  using above = together<Self, Places, index_sequence<I...>, Which, Level, Old>;
  using result =
      invoke_result_t<F &, iter_reference_t<tuple_element_t<I, Places>>...>;

protected:
  F *function = nullptr;

  called_together() = default;
  constexpr called_together(Places at, F *that)
      : above(static_cast<Places &&>(at)), function(that) {}

public:
  using value_type = remove_cvref_t<result>;

  [[nodiscard]] constexpr result operator*() const {
    return detail::invoke(*function, *headstart::get<I>(this->places)...);
  }
  [[nodiscard]] constexpr result operator[](typename above::distance n) const
    requires(Level >= level::random_access)
  {
    return detail::invoke(
        *function, headstart::get<I>(this->places)[static_cast<
                       iter_difference_t<tuple_element_t<I, Places>>>(n)]...);
  }
};

} // namespace detail_walk
} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
