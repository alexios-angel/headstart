#ifndef HEADSTART_DETAIL_COMMON_ITERATOR_HPP
#define HEADSTART_DETAIL_COMMON_ITERATOR_HPP

#include "expected.hpp"
#include "iterator_concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// One type for the beginning and the end of a range where they have two, for
/// functions that want it so.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
template <class It>
concept has_arrow =
    is_plain_pointer<It> || requires(const It &it) { it.operator->(); };
template <class It>
concept has_common_arrow =
    indirectly_readable<const It> &&
    (has_arrow<It> || is_reference_v<iter_reference_t<It>> ||
     constructible_from<iter_value_t<It>, iter_reference_t<It>>);
template <class It>
concept keeps_value =
    constructible_from<iter_value_t<It>, iter_reference_t<It>> &&
    move_constructible<iter_value_t<It>>;
/// What -> and *it++ give for elements that are only values.
template <class T> struct kept_for_arrow {
  T value;
  constexpr const T *operator->() const noexcept {
    return __builtin_addressof(value);
  }
};
template <class T> struct kept_for_star {
  T value;
  constexpr const T &operator*() const noexcept { return value; }
};
} // namespace detail

/// An iterator or the sentinel of its range.
template <input_or_output_iterator It, sentinel_for<It> S>
  requires(!same_as<It, S>) && copyable<It>
class common_iterator {
public:
  constexpr common_iterator()
    requires default_initializable<It>
  = default;
  constexpr common_iterator(It it) : held_(static_cast<It &&>(it)) {}
  constexpr common_iterator(S last)
      : held_(unexpect, static_cast<S &&>(last)) {}
  template <class Other, class OtherS>
    requires convertible_to<const Other &, It> &&
             convertible_to<const OtherS &, S>
  constexpr common_iterator(const common_iterator<Other, OtherS> &other)
      : held_(other.held_) {}
  template <class Other, class OtherS>
    requires convertible_to<const Other &, It> &&
             convertible_to<const OtherS &, S> &&
             assignable_from<It &, const Other &> &&
             assignable_from<S &, const OtherS &>
  constexpr common_iterator &
  operator=(const common_iterator<Other, OtherS> &other) {
    if (other.held_.has_value()) {
      held_ = *other.held_;
    } else {
      held_ = unexpected<S>(other.held_.error());
    }
    return *this;
  }

  [[nodiscard]] constexpr decltype(auto) operator*() { return **held_; }
  [[nodiscard]] constexpr decltype(auto) operator*() const
    requires detail::dereferenceable<const It>
  {
    return **held_;
  }
  [[nodiscard]] constexpr auto operator->() const
    requires detail::has_common_arrow<It>
  {
    if constexpr (detail::has_arrow<It>) {
      return *held_;
    } else if constexpr (is_reference_v<iter_reference_t<It>>) {
      auto &&element = **held_;
      return __builtin_addressof(element);
    } else {
      return detail::kept_for_arrow<iter_value_t<It>>{**held_};
    }
  }

  constexpr common_iterator &operator++() {
    ++*held_;
    return *this;
  }
  constexpr decltype(auto) operator++(int) {
    if constexpr (forward_iterator<It>) {
      common_iterator old = *this;
      ++*held_;
      return old;
    } else if constexpr (requires(It &it) {
                           { *it++ } -> detail::has_reference;
                         } || !detail::keeps_value<It>) {
      return (*held_)++;
    } else {
      detail::kept_for_star<iter_value_t<It>> old{**held_};
      ++*held_;
      return old;
    }
  }

  // Visual Studio can't copy an empty sentinel in a constant right out of
  // error(), so it gets a name first.

  /// Two ends are equal, and so are two iterators that nothing can compare.
  template <class Other, sentinel_for<It> OtherS>
    requires sentinel_for<S, Other>
  [[nodiscard]] friend constexpr bool
  operator==(const common_iterator &a,
             const common_iterator<Other, OtherS> &b) {
    if (a.held_.has_value() && !b.held_.has_value()) {
      const OtherS &last = b.held_.error();
      return *a.held_ == last;
    }
    if (!a.held_.has_value() && b.held_.has_value()) {
      const S &last = a.held_.error();
      return last == *b.held_;
    }
    if constexpr (equality_comparable_with<It, Other>) {
      return !a.held_.has_value() || *a.held_ == *b.held_;
    } else {
      return true;
    }
  }
  template <sized_sentinel_for<It> Other, sized_sentinel_for<It> OtherS>
    requires sized_sentinel_for<S, Other>
  [[nodiscard]] friend constexpr iter_difference_t<Other>
  operator-(const common_iterator &a, const common_iterator<Other, OtherS> &b) {
    if (a.held_.has_value() && b.held_.has_value()) {
      return *a.held_ - *b.held_;
    }
    if (a.held_.has_value()) {
      const OtherS &last = b.held_.error();
      return *a.held_ - last;
    }
    if (b.held_.has_value()) {
      const S &last = a.held_.error();
      return last - *b.held_;
    }
    return 0;
  }

  [[nodiscard]] friend constexpr detail::moved_reference<It>
  iter_move(const common_iterator &it) noexcept(
      noexcept(ranges::iter_move(declval<const It &>())))
    requires input_iterator<It>
  {
    return ranges::iter_move(*it.held_);
  }
  template <indirectly_swappable<It> Other, class OtherS>
  friend constexpr void iter_swap(
      const common_iterator &a,
      const common_iterator<Other, OtherS>
          &b) noexcept(noexcept(ranges::iter_swap(declval<const It &>(),
                                                  declval<const Other &>()))) {
    ranges::iter_swap(*a.held_, *b.held_);
  }

private:
  template <input_or_output_iterator Other, sentinel_for<Other> OtherS>
    requires(!same_as<Other, OtherS>) && copyable<Other>
  friend class common_iterator;

  // An expected is what is needed here: one of two things, and which one it is.
  expected<It, S> held_;
};

template <class It, class S>
struct incrementable_traits<common_iterator<It, S>> {
  using difference_type = iter_difference_t<It>;
};

namespace detail {
template <class It>
concept has_forward_category =
    level_from<typename iterator_traits<It>::iterator_category>::value >=
    level::forward;
template <class Common> constexpr auto find_arrow() {
  if constexpr (requires(const Common &it) { it.operator->(); }) {
    return type_identity<decltype(declval<const Common &>().operator->())>();
  } else {
    return type_identity<void>();
  }
}
} // namespace detail
template <input_iterator It, class S>
struct iterator_traits<common_iterator<It, S>> {
  using iterator_concept =
      conditional_t<forward_iterator<It>, forward_iterator_tag,
                    input_iterator_tag>;
  using iterator_category =
      conditional_t<detail::has_forward_category<It>, forward_iterator_tag,
                    input_iterator_tag>;
  using pointer =
      typename decltype(detail::find_arrow<common_iterator<It, S>>())::type;
  using value_type = iter_value_t<It>;
  using difference_type = iter_difference_t<It>;
  using reference = iter_reference_t<It>;
};

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
