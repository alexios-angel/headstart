#ifndef HEADSTART_DETAIL_SUBRANGE_HPP
#define HEADSTART_DETAIL_SUBRANGE_HPP

#include "range_steps.hpp"
#include "tuple_protocol.hpp"
#include "view_interface.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Two ends as one range: ranges::subrange. Algorithms that find a part of a
/// range give one of these.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// Whether a subrange knows its size at once.
enum class subrange_kind : bool { unsized, sized };

namespace detail_subrange {
/// Whether one pointer turns into another one that counts in other steps, as
/// from a class to its base. An array of the one isn't an array of the other.
template <class From, class To>
concept changes_steps =
    detail::is_plain_pointer<From> && detail::is_plain_pointer<To> &&
    !is_convertible_v<remove_reference_t<decltype(*declval<From &>())> (*)[],
                      remove_reference_t<decltype(*declval<To &>())> (*)[]>;
template <class From, class To>
concept becomes =
    convertible_to<From, To> && !changes_steps<decay_t<From>, decay_t<To>>;
/// A pair, a tuple or another type of two parts that can hold both ends.
template <class T, class It, class S>
concept holds_both =
    !range<T> && !is_reference_v<T> &&
    requires {
      tuple_size<T>::value;
      requires tuple_size<T>::value == 2;
    } && constructible_from<T, It, S> && becomes<It, tuple_element_t<0, T>> &&
    convertible_to<S, tuple_element_t<1, T>>;

/// The size of a subrange, where the ends don't tell it.
template <class Size, bool Kept> struct size_store {
  Size value = 0;
};
template <class Size> struct size_store<Size, false> {};
} // namespace detail_subrange

/// The part of a range between an iterator and an end:
///
///     hs::ranges::subrange part(numbers.begin() + 2, numbers.end());
///     for (int x : part) { ... }
///     auto [first, last] = part;
///
/// It is a view: a copy looks at the same elements.
template <input_or_output_iterator It, sentinel_for<It> S = It,
          subrange_kind Kind = sized_sentinel_for<S, It>
                                   ? subrange_kind::sized
                                   : subrange_kind::unsized>
  requires(Kind == subrange_kind::sized || !sized_sentinel_for<S, It>)
class subrange : public view_interface<subrange<It, S, Kind>> {
  using distance = iter_difference_t<It>;
  using count = detail::unsigned_of<distance>;
  static constexpr bool is_sized = Kind == subrange_kind::sized;
  static constexpr bool keeps_size = is_sized && !sized_sentinel_for<S, It>;

  // An end without data takes no room.
  HEADSTART_NO_UNIQUE_ADDRESS It first_ = It();
  HEADSTART_NO_UNIQUE_ADDRESS S last_ = S();
  HEADSTART_NO_UNIQUE_ADDRESS detail_subrange::size_store<count, keeps_size>
      kept_{};

public:
  subrange()
    requires default_initializable<It>
  = default;
  template <detail_subrange::becomes<It> From>
    requires(!keeps_size)
  constexpr subrange(From from, S upto)
      : first_(static_cast<From &&>(from)), last_(static_cast<S &&>(upto)) {}
  /// For ends that don't tell how far they are apart. The number has to be
  /// right.
  template <detail_subrange::becomes<It> From>
    requires is_sized
  constexpr subrange(From from, S upto, count size)
      : first_(static_cast<From &&>(from)), last_(static_cast<S &&>(upto)) {
    if constexpr (keeps_size) {
      kept_.value = size;
    } else {
      HEADSTART_EXPECT(static_cast<count>(last_ - first_) == size,
                       "a subrange has another size than it was told");
    }
  }
  template <detail::different_from<subrange> R>
    requires borrowed_range<R> && detail_subrange::becomes<iterator_t<R>, It> &&
             convertible_to<sentinel_t<R>, S> && (!keeps_size)
  constexpr subrange(R &&range)
      : subrange(ranges::begin(range), ranges::end(range)) {}
  template <detail::different_from<subrange> R>
    requires borrowed_range<R> && detail_subrange::becomes<iterator_t<R>, It> &&
             convertible_to<sentinel_t<R>, S> && keeps_size && sized_range<R>
  constexpr subrange(R &&range)
      : subrange(range, static_cast<count>(ranges::size(range))) {}
  template <borrowed_range R>
    requires is_sized && detail_subrange::becomes<iterator_t<R>, It> &&
             convertible_to<sentinel_t<R>, S>
  constexpr subrange(R &&range, count size)
      : subrange(ranges::begin(range), ranges::end(range), size) {}

  template <detail::different_from<subrange> Pair>
    requires detail_subrange::holds_both<Pair, const It &, const S &>
  constexpr operator Pair() const {
    return Pair(first_, last_);
  }

  [[nodiscard]] constexpr It begin() const
    requires copyable<It>
  {
    return first_;
  }
  /// An iterator that can't be copied is given away, so ask for it once.
  [[nodiscard]] constexpr It begin()
    requires(!copyable<It>)
  {
    return static_cast<It &&>(first_);
  }
  [[nodiscard]] constexpr S end() const { return last_; }
  [[nodiscard]] constexpr bool empty() const { return first_ == last_; }
  [[nodiscard]] constexpr count size() const
    requires is_sized
  {
    if constexpr (keeps_size) {
      return kept_.value;
    } else {
      return static_cast<count>(last_ - first_);
    }
  }

  /// The same part without its first elements, or with some more before them.
  [[nodiscard]] constexpr subrange next(distance n = 1) const &
    requires forward_iterator<It>
  {
    subrange part = *this;
    part.advance(n);
    return part;
  }
  [[nodiscard]] constexpr subrange next(distance n = 1) && {
    advance(n);
    return static_cast<subrange &&>(*this);
  }
  [[nodiscard]] constexpr subrange prev(distance n = 1) const
    requires bidirectional_iterator<It>
  {
    subrange part = *this;
    part.advance(-n);
    return part;
  }
  /// Moves the beginning, but not behind the end.
  constexpr subrange &advance(distance n) {
    const distance left = walk(n);
    if constexpr (keeps_size) {
      kept_.value -= static_cast<count>(n - left);
    }
    return *this;
  }

private:
  /// Returns how many steps were left. On the way back nothing ends it.
  constexpr distance walk(distance n) {
    if constexpr (bidirectional_iterator<It>) {
      if (n < 0) {
        ranges::advance(first_, n);
        return 0;
      }
    }
    return ranges::advance(first_, n, last_);
  }
};

template <input_or_output_iterator It, sentinel_for<It> S>
subrange(It, S) -> subrange<It, S>;
template <input_or_output_iterator It, sentinel_for<It> S>
subrange(It, S, detail::unsigned_of<iter_difference_t<It>>)
    -> subrange<It, S, subrange_kind::sized>;
template <borrowed_range R>
subrange(R &&) -> subrange<iterator_t<R>, sentinel_t<R>,
                           (sized_range<R> ||
                            sized_sentinel_for<sentinel_t<R>, iterator_t<R>>)
                               ? subrange_kind::sized
                               : subrange_kind::unsized>;
template <borrowed_range R>
subrange(R &&, detail::unsigned_of<range_difference_t<R>>)
    -> subrange<iterator_t<R>, sentinel_t<R>, subrange_kind::sized>;

/// The beginning, get<0>(part), or the end, get<1>(part).
template <size_t Index, class It, class S, subrange_kind Kind>
  requires((Index == 0 && copyable<It>) || Index == 1)
[[nodiscard]] constexpr auto get(const subrange<It, S, Kind> &part) {
  if constexpr (Index == 0) {
    return part.begin();
  } else {
    return part.end();
  }
}
template <size_t Index, class It, class S, subrange_kind Kind>
  requires(Index < 2)
[[nodiscard]] constexpr auto get(subrange<It, S, Kind> &&part) {
  if constexpr (Index == 0) {
    return part.begin();
  } else {
    return part.end();
  }
}

template <class It, class S, subrange_kind Kind>
inline constexpr bool enable_borrowed_range<subrange<It, S, Kind>> = true;

struct dangling;
/// What an algorithm gives for a part of a range: nothing that can be used if
/// the range is gone behind the call.
template <range R>
using borrowed_subrange_t =
    conditional_t<borrowed_range<R>, subrange<iterator_t<R>>, dangling>;

} // namespace ranges
using ranges::get;

} // namespace HEADSTART_ABI
} // namespace headstart

HEADSTART_TUPLE_SIZE(2, (headstart::ranges::subrange<It, S, Kind>), class It,
                     class S, headstart::ranges::subrange_kind Kind);
HEADSTART_BEGIN_STD
template <decltype(sizeof(0)) Index, class It, class S,
          headstart::ranges::subrange_kind Kind>
struct tuple_element<Index, headstart::ranges::subrange<It, S, Kind>>
    : headstart::detail::nth_type<Index, It, S> {
  static_assert(Index < 2, "a subrange has only the parts 0 and 1");
};
// What get() gives is a new object, so it isn't const.
template <decltype(sizeof(0)) Index, class It, class S,
          headstart::ranges::subrange_kind Kind>
struct tuple_element<Index, const headstart::ranges::subrange<It, S, Kind>>
    : headstart::detail::nth_type<Index, It, S> {
  static_assert(Index < 2, "a subrange has only the parts 0 and 1");
};
HEADSTART_END_STD
#endif

#endif
