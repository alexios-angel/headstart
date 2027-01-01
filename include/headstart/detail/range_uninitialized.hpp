#ifndef HEADSTART_DETAIL_RANGE_UNINITIALIZED_HPP
#define HEADSTART_DETAIL_RANGE_UNINITIALIZED_HPP

#include "../config.hpp"

#if HEADSTART_CONCEPTS
#include "dangling.hpp"
#include "range_results.hpp"
#include "uninitialized.hpp"
#endif

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Making and ending rows of objects in memory that has none, for ranges.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

template <class In, class Out>
using uninitialized_copy_result = in_out_result<In, Out>;
template <class In, class Out>
using uninitialized_copy_n_result = in_out_result<In, Out>;
template <class In, class Out>
using uninitialized_move_result = in_out_result<In, Out>;
template <class In, class Out>
using uninitialized_move_n_result = in_out_result<In, Out>;

namespace detail_algorithms {

/// An iterator over objects themselves, and not over what stands for them.
template <class It>
concept over_objects =
    input_iterator<It> && is_lvalue_reference_v<iter_reference_t<It>> &&
    same_as<remove_cvref_t<iter_reference_t<It>>, iter_value_t<It>>;
template <class It>
concept over_memory = over_objects<It> && forward_iterator<It>;
template <class R>
concept range_of_objects = range<R> && over_objects<iterator_t<R>>;
template <class R>
concept range_of_memory = range<R> && over_memory<iterator_t<R>>;

struct object_maker {
  template <class T, class... Args>
  constexpr auto operator()(T *place, Args &&...args) const
      -> decltype(headstart::construct_at(place,
                                          static_cast<Args &&>(args)...)) {
    return headstart::construct_at(place, static_cast<Args &&>(args)...);
  }
};
struct object_ender {
  template <destructible T> constexpr void operator()(T *place) const noexcept {
    detail::unmake(*place);
  }
};
struct ender {
  template <over_objects It, sentinel_for<It> S>
    requires destructible<iter_value_t<It>>
  constexpr It operator()(It first, S last) const noexcept {
    for (; first != last; ++first) {
      detail::unmake(*first);
    }
    return first;
  }
  template <range_of_objects R>
    requires destructible<range_value_t<R>>
  constexpr borrowed_iterator_t<R> operator()(R &&r) const noexcept {
    return (*this)(ranges::begin(r), ranges::end(r));
  }
};
struct counted_ender {
  template <over_objects It>
    requires destructible<iter_value_t<It>>
  constexpr It operator()(It first,
                          iter_difference_t<It> count) const noexcept {
    for (; count > 0; ++first, --count) {
      detail::unmake(*first);
    }
    return first;
  }
};

// Each `make` below makes one object at a place that it is given.
struct make_nothing {
  template <class T> static constexpr bool works = default_initializable<T>;
  constexpr void operator()(auto *place) const { detail::make_empty(place); }
};
struct make_zero {
  template <class T> static constexpr bool works = default_initializable<T>;
  constexpr void operator()(auto *place) const { detail::make(place); }
};
/// Makes a whole row, all of them from nothing.
template <class Make> struct row_maker {
  template <over_memory It, sentinel_for<It> S>
    requires(Make::template works<iter_value_t<It>>)
  constexpr It operator()(It first, S last) const {
    return detail::make_row(
        first, [&] { return first != last; },
        [&](auto *place) {
          Make()(place);
          ++first;
        });
  }
  template <range_of_memory R>
    requires(Make::template works<range_value_t<R>>)
  constexpr borrowed_iterator_t<R> operator()(R &&r) const {
    return (*this)(ranges::begin(r), ranges::end(r));
  }
};
template <class Make> struct counted_row_maker {
  template <over_memory It>
    requires(Make::template works<iter_value_t<It>>)
  constexpr It operator()(It first, iter_difference_t<It> count) const {
    return detail::make_row(
        first, [&] { return count > 0; },
        [&](auto *place) {
          Make()(place);
          --count;
        });
  }
};

/// Makes a row of copies of one value.
struct memory_filler {
  template <over_memory It, sentinel_for<It> S, class T = iter_value_t<It>>
    requires constructible_from<iter_value_t<It>, const T &>
  constexpr It operator()(It first, S last, const T &value) const {
    return detail::make_row(
        first, [&] { return first != last; },
        [&](auto *place) {
          detail::make(place, value);
          ++first;
        });
  }
  template <range_of_memory R, class T = range_value_t<R>>
    requires constructible_from<range_value_t<R>, const T &>
  constexpr borrowed_iterator_t<R> operator()(R &&r, const T &value) const {
    return (*this)(ranges::begin(r), ranges::end(r), value);
  }
};
struct counted_memory_filler {
  template <over_memory It, class T = iter_value_t<It>>
    requires constructible_from<iter_value_t<It>, const T &>
  constexpr It operator()(It first, iter_difference_t<It> count,
                          const T &value) const {
    return detail::make_row(
        first, [&] { return count > 0; },
        [&](auto *place) {
          detail::make(place, value);
          --count;
        });
  }
};

struct read_copy {
  template <class It> using given = iter_reference_t<It>;
  template <class It> static constexpr decltype(auto) read(const It &from) {
    return *from;
  }
};
struct read_moved {
  template <class It> using given = iter_rvalue_reference_t<It>;
  template <class It> static constexpr decltype(auto) read(const It &from) {
    return ranges::iter_move(from);
  }
};
/// Makes a row of what it reads elsewhere, until either of them ends.
template <class Read, class From, class More, class To, class S>
constexpr in_out_result<From, To> transfer(From from, More more, To to,
                                           const S &end) {
  To at = to;
  to = detail::make_row(
      static_cast<To &&>(to), [&] { return at != end && more(from); },
      [&](auto *place) {
        detail::make(place, Read::read(from));
        ++from;
        ++at;
      });
  return {static_cast<From &&>(from), static_cast<To &&>(to)};
}
/// Whether both are rows of bytes whose lengths are known.
template <class Read, class From, class To, class S>
concept copies_block =
    detail::copies_as_bytes<From, To, typename Read::template given<From>> &&
    sized_sentinel_for<S, To>;

template <class Read> struct row_reader {
  template <input_iterator From, sentinel_for<From> FromEnd, over_memory To,
            sentinel_for<To> ToEnd>
    requires constructible_from<iter_value_t<To>,
                                typename Read::template given<From>>
  constexpr in_out_result<From, To> operator()(From from, FromEnd from_end,
                                               To to, ToEnd to_end) const {
    if constexpr (copies_block<Read, From, To, ToEnd> &&
                  sized_sentinel_for<FromEnd, From>) {
      if (!__builtin_is_constant_evaluated()) {
        const auto given = static_cast<ptrdiff_t>(from_end - from);
        const auto room = static_cast<ptrdiff_t>(to_end - to);
        const ptrdiff_t fitting = given < room ? given : room;
        detail::copy_row_as_bytes(from, static_cast<size_t>(fitting), to);
        return {from + fitting, to + fitting};
      }
    }
    return detail_algorithms::transfer<Read>(
        static_cast<From &&>(from),
        [&](const From &at) { return at != from_end; }, static_cast<To &&>(to),
        to_end);
  }
  template <input_range From, range_of_memory To>
    requires constructible_from<range_value_t<To>,
                                typename Read::template given<iterator_t<From>>>
  constexpr in_out_result<borrowed_iterator_t<From>, borrowed_iterator_t<To>>
  operator()(From &&from, To &&to) const {
    auto result = (*this)(ranges::begin(from), ranges::end(from),
                          ranges::begin(to), ranges::end(to));
    return {
        static_cast<iterator_t<From> &&>(result.in),
        static_cast<iterator_t<To> &&>(result.out),
    };
  }
};
template <class Read> struct counted_row_reader {
  template <input_iterator From, over_memory To, sentinel_for<To> ToEnd>
    requires constructible_from<iter_value_t<To>,
                                typename Read::template given<From>>
  constexpr in_out_result<From, To> operator()(From from,
                                               iter_difference_t<From> count,
                                               To to, ToEnd to_end) const {
    if constexpr (random_access_iterator<From>) {
      const auto goal = from + (count > 0 ? count : 0);
      return row_reader<Read>()(static_cast<From &&>(from), goal,
                                static_cast<To &&>(to), to_end);
    } else {
      return detail_algorithms::transfer<Read>(
          static_cast<From &&>(from), [&](const From &) { return count-- > 0; },
          static_cast<To &&>(to), to_end);
    }
  }
};
} // namespace detail_algorithms

/// Makes an object of these arguments at a place that has none.
inline constexpr detail_algorithms::object_maker construct_at{};
/// Ends an object. The memory stays.
inline constexpr detail_algorithms::object_ender destroy_at{};
inline constexpr detail_algorithms::ender destroy{};
inline constexpr detail_algorithms::counted_ender destroy_n{};
/// Makes objects of nothing. Numbers have any value until they get one.
inline constexpr detail_algorithms::row_maker<detail_algorithms::make_nothing>
    uninitialized_default_construct{};
inline constexpr detail_algorithms::counted_row_maker<
    detail_algorithms::make_nothing>
    uninitialized_default_construct_n{};
/// Makes objects of nothing. Numbers become 0.
inline constexpr detail_algorithms::row_maker<detail_algorithms::make_zero>
    uninitialized_value_construct{};
inline constexpr detail_algorithms::counted_row_maker<
    detail_algorithms::make_zero>
    uninitialized_value_construct_n{};
inline constexpr detail_algorithms::memory_filler uninitialized_fill{};
inline constexpr detail_algorithms::counted_memory_filler
    uninitialized_fill_n{};
/// Makes copies of the objects of another range, until either of them ends.
inline constexpr detail_algorithms::row_reader<detail_algorithms::read_copy>
    uninitialized_copy{};
inline constexpr detail_algorithms::counted_row_reader<
    detail_algorithms::read_copy>
    uninitialized_copy_n{};
/// The same, but moves from the others.
inline constexpr detail_algorithms::row_reader<detail_algorithms::read_moved>
    uninitialized_move{};
inline constexpr detail_algorithms::counted_row_reader<
    detail_algorithms::read_moved>
    uninitialized_move_n{};

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
