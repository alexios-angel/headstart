#ifndef HEADSTART_DETAIL_UNINITIALIZED_HPP
#define HEADSTART_DETAIL_UNINITIALIZED_HPP

#include "advance.hpp"
#include "blocks.hpp"
#include "construct.hpp"
#include "pointer_traits.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Making and ending whole rows of objects in memory that has none.

namespace headstart {
inline namespace HEADSTART_ABI {

template <class First, class Second> struct pair;

/// Makes an object of these arguments at a place that has none.
template <class T, class... Args,
          class = decltype(::new (detail::placement{}, declval<void *>())
                               T(declval<Args>()...))>
constexpr T *construct_at(T *place, Args &&...args) {
  static_assert(!is_const_v<T>, "a constant object can't be changed");
  return detail::make(place, static_cast<Args &&>(args)...);
}
/// Ends an object. The memory stays.
template <class T, class... Never>
constexpr void destroy_at(T *place, detail::never<Never>...) {
  detail::unmake(*place);
}
/// Ends all objects from the first to the last.
template <class It, class... Never>
constexpr void destroy([[maybe_unused]] It first, [[maybe_unused]] It last,
                       detail::never<Never>...) {
  if constexpr (!detail::ends_as_bytes<detail::iter_value<It>>) {
    for (; first != last; ++first) {
      detail::unmake(*first);
    }
  }
}
/// Ends this many objects and gives the place behind them.
template <class It, class Size, class... Never>
constexpr It destroy_n(It first, Size count, detail::never<Never>...) {
  if constexpr (detail::ends_as_bytes<detail::iter_value<It>>) {
    headstart::advance(first, count);
  } else {
    for (; count > 0; static_cast<void>(++first), --count) {
      detail::unmake(*first);
    }
  }
  return first;
}

namespace detail {
/// Ends the objects of a row again if the next one can't be made.
template <class It> struct row_guard {
  It first;
  It &last;
  bool done = false;
  HEADSTART_CONSTEXPR20 ~row_guard() {
    if (!done) {
      headstart::destroy(first, last);
    }
  }
};

/// Makes objects as long as there is more to make them of. `more` says so, and
/// `make` makes one at the place that it is given.
template <class It, class More, class Make>
constexpr It make_row(It out, More more, Make make) {
  if constexpr (ends_as_bytes<iter_value<It>>) {
    for (; more(); ++out) {
      make(__builtin_addressof(*out));
    }
  } else {
    row_guard<It> guard{out, out};
    for (; more(); ++out) {
      make(__builtin_addressof(*out));
    }
    guard.done = true;
  }
  return out;
}

/// Whether objects can be made by copying the bytes of others, which have to be
/// side by side, as their copies.
template <class From, class To, class Given>
inline constexpr bool copies_as_bytes =
    level_of<From> == level::contiguous && level_of<To> == level::contiguous &&
    is_same_v<iter_value<From>, iter_value<To>> &&
    __is_trivially_copyable(iter_value<To>) &&
    __is_trivially_constructible(iter_value<To>, Given);

template <class From, class To>
To copy_row_as_bytes(From from, size_t count, To to) noexcept {
  if (count != 0) {
    detail::copy_bytes(
        const_cast<remove_cv_t<iter_value<To>> *>(headstart::to_address(to)),
        headstart::to_address(from), count * sizeof(iter_value<To>));
  }
  return to + static_cast<iter_difference<To>>(count);
}
} // namespace detail

/// Makes copies of a row of objects.
template <class From, class To, class... Never>
constexpr To uninitialized_copy(From first, From last, To to,
                                detail::never<Never>...) {
  if constexpr (detail::copies_as_bytes<From, To,
                                        detail::iter_reference<From>>) {
    if (!__builtin_is_constant_evaluated()) {
      return detail::copy_row_as_bytes(first, static_cast<size_t>(last - first),
                                       to);
    }
  }
  return detail::make_row(
      to, [&] { return first != last; },
      [&](auto *place) {
        detail::make(place, *first);
        ++first;
      });
}
template <class From, class Size, class To, class... Never>
constexpr To uninitialized_copy_n(From first, Size count, To to,
                                  detail::never<Never>...) {
  if constexpr (detail::level_of<From> >= detail::level::random_access) {
    return count > 0
               ? headstart::uninitialized_copy(
                     first,
                     first + static_cast<detail::iter_difference<From>>(count),
                     to)
               : to;
  } else {
    return detail::make_row(
        to, [&] { return count > 0; },
        [&](auto *place) {
          detail::make(place, *first);
          ++first;
          --count;
        });
  }
}
/// Makes a row of objects by moving from others.
template <class From, class To, class... Never>
constexpr To uninitialized_move(From first, From last, To to,
                                detail::never<Never>...) {
  if constexpr (detail::copies_as_bytes<From, To,
                                        decltype(headstart::move(*first))>) {
    if (!__builtin_is_constant_evaluated()) {
      return detail::copy_row_as_bytes(first, static_cast<size_t>(last - first),
                                       to);
    }
  }
  return detail::make_row(
      to, [&] { return first != last; },
      [&](auto *place) {
        detail::make(place, headstart::move(*first));
        ++first;
      });
}
/// Gives both ends, for which a program needs <utility>.
template <class From, class Size, class To, class... Never>
constexpr pair<From, To> uninitialized_move_n(From first, Size count, To to,
                                              detail::never<Never>...) {
  if constexpr (detail::level_of<From> >= detail::level::random_access) {
    const From last =
        count > 0 ? first + static_cast<detail::iter_difference<From>>(count)
                  : first;
    return {last, headstart::uninitialized_move(first, last, to)};
  } else {
    const To end = detail::make_row(
        to, [&] { return count > 0; },
        [&](auto *place) {
          detail::make(place, headstart::move(*first));
          ++first;
          --count;
        });
    return {first, end};
  }
}

/// Makes copies of one value.
template <class It, class T, class... Never>
constexpr void uninitialized_fill(It first, It last, const T &value,
                                  detail::never<Never>...) {
  static_cast<void>(detail::make_row(
      first, [&] { return first != last; },
      [&](auto *place) {
        detail::make(place, value);
        ++first;
      }));
}
template <class It, class Size, class T, class... Never>
constexpr It uninitialized_fill_n(It first, Size count, const T &value,
                                  detail::never<Never>...) {
  return detail::make_row(
      first, [&] { return count > 0; },
      [&](auto *place) {
        detail::make(place, value);
        --count;
      });
}
/// Makes objects of nothing. Numbers become 0.
template <class It, class... Never>
constexpr void uninitialized_value_construct(It first, It last,
                                             detail::never<Never>...) {
  static_cast<void>(detail::make_row(
      first, [&] { return first != last; },
      [&](auto *place) {
        detail::make(place);
        ++first;
      }));
}
template <class It, class Size, class... Never>
constexpr It uninitialized_value_construct_n(It first, Size count,
                                             detail::never<Never>...) {
  return detail::make_row(
      first, [&] { return count > 0; },
      [&](auto *place) {
        detail::make(place);
        --count;
      });
}
/// Makes objects of nothing. Numbers have any value until they get one.
template <class It, class... Never>
constexpr void uninitialized_default_construct(It first, It last,
                                               detail::never<Never>...) {
  static_cast<void>(detail::make_row(
      first, [&] { return first != last; },
      [&](auto *place) {
        detail::make_empty(place);
        ++first;
      }));
}
template <class It, class Size, class... Never>
constexpr It uninitialized_default_construct_n(It first, Size count,
                                               detail::never<Never>...) {
  return detail::make_row(
      first, [&] { return count > 0; },
      [&](auto *place) {
        detail::make_empty(place);
        --count;
      });
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
