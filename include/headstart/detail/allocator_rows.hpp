#ifndef HEADSTART_DETAIL_ALLOCATOR_ROWS_HPP
#define HEADSTART_DETAIL_ALLOCATOR_ROWS_HPP

#include "allocator_traits.hpp"
#include "fill.hpp"
#include "uninitialized.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Rows of elements in the memory of a container. An allocator may have
/// functions of its own that make and end each element. Most of them leave that
/// to us, and then a whole row can be made, moved and ended at once.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Whether an allocator leaves it to us how a T is made of these.
template <class Alloc, class T, class... Args>
inline constexpr bool leaves_making =
    !decltype(detail::has_construct<Alloc, T, Args...>(0))::value;
template <class U, class T, class... Args>
inline constexpr bool leaves_making<std::allocator<U>, T, Args...> = true;
/// Whether an allocator leaves it to us how a T ends.
template <class Alloc, class T>
inline constexpr bool leaves_ending =
    !decltype(detail::has_destroy<Alloc, T>(0))::value;
template <class U, class T>
inline constexpr bool leaves_ending<std::allocator<U>, T> = true;

/// Whether an object can go to another place as bytes, if nobody ends it at the
/// old one. A class that owns memory can, too, as long as no pointer leads into
/// the object itself. It says so with `using headstart_moves_as_bytes = the
/// class;`.
template <class T, class = void>
inline constexpr bool moves_as_bytes = __is_trivially_copyable(T);
template <class T>
inline constexpr bool
    moves_as_bytes<T, void_t<typename T::headstart_moves_as_bytes>> =
        is_same_v<typename T::headstart_moves_as_bytes, T>;

template <class Alloc, class T>
inline constexpr bool relocates_as_bytes =
    moves_as_bytes<T> && leaves_making<Alloc, T, T> && leaves_ending<Alloc, T>;
/// Whether relocate() can't throw.
template <class Alloc, class T>
inline constexpr bool relocates_quietly =
    relocates_as_bytes<Alloc, T> || is_nothrow_constructible_v<T, T>;

template <class T> T *move_row_as_bytes(T *from, size_t count, T *to) noexcept {
  if (count != 0) {
    detail::move_bytes(static_cast<void *>(to), from, count * sizeof(T));
  }
  return to + count;
}

/// Ends all elements of a row.
template <class Alloc, class T>
HEADSTART_CONSTEXPR20 void end_row([[maybe_unused]] Alloc &alloc, T *first,
                                   T *last) noexcept {
  if constexpr (leaves_ending<Alloc, T>) {
    headstart::destroy(first, last);
  } else {
    for (; first != last; ++first) {
      allocator_traits<Alloc>::destroy(alloc, first);
    }
  }
}

/// Moves one element to a place that has none, and ends the old one.
template <class Alloc, class T>
HEADSTART_CONSTEXPR20 void relocate_one(Alloc &alloc, T *from, T *to) {
  allocator_traits<Alloc>::construct(alloc, to, static_cast<T &&>(*from));
  allocator_traits<Alloc>::destroy(alloc, from);
}

/// Moves a row to memory that has no elements, and gives the place behind it.
/// The new place may begin before the old one and overlap with it. It must not
/// be the same: asking that here would be an error in a constant when the two
/// are in different blocks.
template <class Alloc, class T>
HEADSTART_CONSTEXPR20 T *relocate(Alloc &alloc, T *first, T *last, T *to) {
  if constexpr (relocates_as_bytes<Alloc, T>) {
    if (!HEADSTART_IN_CONSTANT20) {
      return detail::move_row_as_bytes(first, static_cast<size_t>(last - first),
                                       to);
    }
  }
  for (; first != last; ++first) {
    detail::relocate_one(alloc, first, to);
    ++to;
  }
  return to;
}
/// The same, so that the row ends at `to`. The new place may end behind the old
/// one and overlap with it.
template <class Alloc, class T>
HEADSTART_CONSTEXPR20 void relocate_backward(Alloc &alloc, T *first, T *last,
                                             T *to) {
  if constexpr (relocates_as_bytes<Alloc, T>) {
    if (!HEADSTART_IN_CONSTANT20) {
      detail::move_row_as_bytes(first, static_cast<size_t>(last - first),
                                to - (last - first));
      return;
    }
  }
  while (first != last) {
    --last;
    --to;
    detail::relocate_one(alloc, last, to);
  }
}

/// Elements that grow into a row. They end with this object, unless somebody
/// takes them. So a constructor that throws leaves nothing behind.
template <class Alloc, class T> struct growing_row {
  Alloc &alloc;
  T *first;
  T *last;

  HEADSTART_CONSTEXPR20 growing_row(Alloc &with, T *place)
      : alloc(with), first(place), last(place) {}
  growing_row(const growing_row &) = delete;
  growing_row &operator=(const growing_row &) = delete;
  HEADSTART_CONSTEXPR20 ~growing_row() { detail::end_row(alloc, first, last); }

  /// Gives the elements to somebody else, and says where they end.
  HEADSTART_CONSTEXPR20 T *take() noexcept {
    first = last;
    return last;
  }

  template <class... Args> HEADSTART_CONSTEXPR20 void add(Args &&...args) {
    allocator_traits<Alloc>::construct(alloc, last,
                                       static_cast<Args &&>(args)...);
    ++last;
  }
  /// Adds this many elements that are all made of the same value, or of
  /// nothing.
  template <class... Args>
  HEADSTART_CONSTEXPR20 void add_same(size_t count, const Args &...args) {
    if constexpr (leaves_making<Alloc, T, const Args &...> &&
                  fills_block<T *, T>) {
      // Numbers can't fail, and a loop that knows that is several times faster.
      if (!HEADSTART_IN_CONSTANT20) {
        detail::fill_block(last, last + count, T(args...));
        last += count;
        return;
      }
    }
    if constexpr (!leaves_making<Alloc, T, const Args &...>) {
      for (; count > 0; --count) {
        add(args...);
      }
    } else if constexpr (sizeof...(Args) == 0) {
      last = headstart::uninitialized_value_construct_n(last, count);
    } else {
      last = headstart::uninitialized_fill_n(last, count, args...);
    }
  }
  /// Adds copies of the elements of another row, or moves from them if they
  /// have no copies.
  HEADSTART_CONSTEXPR20 void add_copies(T *from, T *end) {
    if constexpr (is_constructible_v<T, const T &>) {
      add_from(static_cast<const T *>(from), static_cast<const T *>(end));
    } else {
      for (; from != end; ++from) {
        add(static_cast<T &&>(*from));
      }
    }
  }
  /// Adds the elements of a range.
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void add_from(From from, End end) {
    if constexpr (leaves_making<Alloc, T, iter_reference<From>> &&
                  is_same_v<From, End>) {
      last = headstart::uninitialized_copy(from, end, last);
    } else {
      for (; from != end; ++from) {
        add(*from);
      }
    }
  }
};

/// How many elements there are up to the end, which may have another type. On a
/// system with 32 bits a row of 64-bit numbers can have more than a size_t can
/// say. Then this is the largest one, and every container refuses so many.
template <class It, class End>
[[nodiscard]] constexpr size_t count_between(It first, End last) {
  constexpr auto most = static_cast<size_t>(-1);
  unsigned long long count = 0;
  if constexpr (is_same_v<It, End>) {
    count = static_cast<unsigned long long>(headstart::distance(first, last));
  } else {
    for (; first != last; ++first) {
      ++count;
    }
  }
  return count < most ? static_cast<size_t>(count) : most;
}

/// An element that is made before it gets its place, because its arguments may
/// be parts of elements that have to move first.
template <class Alloc, class T> struct temporary {
  Alloc &alloc;
  union {
    T value;
  };

  template <class... Args>
  explicit HEADSTART_CONSTEXPR20 temporary(Alloc &with, Args &&...args)
      : alloc(with) {
    allocator_traits<Alloc>::construct(alloc, __builtin_addressof(value),
                                       static_cast<Args &&>(args)...);
  }
  temporary(const temporary &) = delete;
  temporary &operator=(const temporary &) = delete;
  HEADSTART_CONSTEXPR20 ~temporary() {
    allocator_traits<Alloc>::destroy(alloc, __builtin_addressof(value));
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
