#ifndef HEADSTART_DETAIL_VARIANT_STORAGE_HPP
#define HEADSTART_DETAIL_VARIANT_STORAGE_HPP

#include "construct.hpp"
#include "decay.hpp"
#include "sequence.hpp"
#include "special_members.hpp"
#include "tuple_protocol.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Room for a value of one of several types, and the number of that type.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// A list of types as one type, so that each part of the tree below names one
/// and not all of them.
template <class... T> struct choices {
  template <size_t Index> using at = nth_type_t<Index, T...>;
};

/// Room for one of the types First to First + Count - 1, cut in halves until
/// one type is left. In a chain of unions the last type would be as many steps
/// away as there are types, and a constant may have only 512.
///
/// The one with a destructor of its own is for types that have to be ended,
/// which the variant does.
template <class List, size_t First, size_t Count, bool EndsAsBytes>
union variant_room;

#define HEADSTART_VARIANT_ROOM(ends_as_bytes, ...)                             \
  template <class List, size_t First, size_t Count>                            \
  union variant_room<List, First, Count, ends_as_bytes> {                      \
    static constexpr size_t count = Count;                                     \
    static constexpr size_t middle = First + (Count / 2);                      \
    char nothing;                                                              \
    variant_room<List, First, Count / 2, ends_as_bytes> low;                   \
    variant_room<List, middle, Count - (Count / 2), ends_as_bytes> high;       \
    constexpr variant_room() noexcept : nothing(0) {}                          \
    template <size_t Index, class... Args,                                     \
              enable_if_t<(Index < middle), int> = 0>                          \
    constexpr explicit variant_room(in_place_index_t<Index> at,                \
                                    Args &&...args)                            \
        : low(at, static_cast<Args &&>(args)...) {}                            \
    template <size_t Index, class... Args,                                     \
              enable_if_t<(Index >= middle), int> = 0>                         \
    constexpr explicit variant_room(in_place_index_t<Index> at,                \
                                    Args &&...args)                            \
        : high(at, static_cast<Args &&>(args)...) {}                           \
    __VA_ARGS__                                                                \
  };                                                                           \
  template <class List, size_t First>                                          \
  union variant_room<List, First, 1, ends_as_bytes> {                          \
    static constexpr size_t count = 1;                                         \
    char nothing;                                                              \
    typename List::template at<First> value;                                   \
    constexpr variant_room() noexcept : nothing(0) {}                          \
    template <class... Args>                                                   \
    constexpr explicit variant_room(in_place_index_t<First>, Args &&...args)   \
        : value(static_cast<Args &&>(args)...) {}                              \
    __VA_ARGS__                                                                \
  }
HEADSTART_VARIANT_ROOM(true, );
HEADSTART_VARIANT_ROOM(false, HEADSTART_CONSTEXPR20 ~variant_room(){});

/// The value of type number Index, which has to be there.
template <size_t Index, class Room>
constexpr auto &look_up(Room &room) noexcept {
  if constexpr (Room::count == 1) {
    return room.value;
  } else if constexpr (Index < Room::middle) {
    return detail::look_up<Index>(room.low);
  } else {
    return detail::look_up<Index>(room.high);
  }
}

/// Calls f(integral_constant<size_t, index>()), so that an index which is only
/// known now can choose a type. Compilers make one table of all the levels.
template <class R, size_t Count, size_t First = 0, class F>
// NOLINTNEXTLINE(readability-function-cognitive-complexity): 16 equal lines.
constexpr R at_index(size_t index, F &&f) {
#define HEADSTART_AT_INDEX(n)                                                  \
  case First + (n):                                                            \
    if constexpr (First + (n) < Count) {                                       \
      return f(integral_constant<size_t, First + (n)>());                      \
    }                                                                          \
    [[fallthrough]]
  switch (index) {
    HEADSTART_AT_INDEX(0);
    HEADSTART_AT_INDEX(1);
    HEADSTART_AT_INDEX(2);
    HEADSTART_AT_INDEX(3);
    HEADSTART_AT_INDEX(4);
    HEADSTART_AT_INDEX(5);
    HEADSTART_AT_INDEX(6);
    HEADSTART_AT_INDEX(7);
    HEADSTART_AT_INDEX(8);
    HEADSTART_AT_INDEX(9);
    HEADSTART_AT_INDEX(10);
    HEADSTART_AT_INDEX(11);
    HEADSTART_AT_INDEX(12);
    HEADSTART_AT_INDEX(13);
    HEADSTART_AT_INDEX(14);
    HEADSTART_AT_INDEX(15);
  default:
    if constexpr (First + 16 < Count) {
      return detail::at_index<R, Count, First + 16>(index, f);
    } else {
#if HEADSTART_MSVC
      __assume(false);
#else
      __builtin_unreachable();
#endif
    }
  }
}

/// The smallest type that counts to Count and has one number left for "none".
template <size_t Count>
using index_for =
    conditional_t<(Count < 255), unsigned char,
                  conditional_t<(Count < 65535), unsigned short, unsigned>>;

/// The data of a variant and what special_members asks for.
template <class... T> struct variant_storage {
  using index_type = index_for<sizeof...(T)>;
  static constexpr size_t count = sizeof...(T);
  static constexpr index_type none = static_cast<index_type>(-1);
  template <size_t Index> using type_at = nth_type_t<Index, T...>;
  using room_type =
      variant_room<choices<T...>, 0, count, (ends_as_bytes<T> && ...)>;

  room_type room;
  index_type which;

  constexpr explicit variant_storage(unmade) noexcept : which(none) {}
  template <size_t Index, class... Args>
  constexpr explicit variant_storage(in_place_index_t<Index> at, Args &&...args)
      : room(at, static_cast<Args &&>(args)...), which(Index) {}

  /// Calls f(integral_constant<size_t, which>()) if there is a value.
  template <class F> constexpr void with_index(F &&f) const {
    if (which != none) {
      detail::at_index<void, count>(which, f);
    }
  }
  /// Begins a value where there is none. If that fails, there is still none.
  template <size_t Index, class... Args> constexpr void make(Args &&...args) {
    if constexpr (is_written_whole<room_type>) {
      if (__builtin_is_constant_evaluated()) {
        room = room_type(in_place_index<Index>, static_cast<Args &&>(args)...);
        which = Index;
        return;
      }
    }
    detail::make(__builtin_addressof(room), in_place_index<Index>,
                 static_cast<Args &&>(args)...);
    which = Index;
  }
  constexpr void reset() noexcept {
    if constexpr (!(ends_as_bytes<T> && ...)) {
      with_index([this](auto at) {
        detail::unmake(detail::look_up<decltype(at)::value>(room));
      });
    }
    which = none;
  }
  template <size_t Index, class... Args>
  constexpr type_at<Index> &replace(Args &&...args) {
    reset();
    make<Index>(static_cast<Args &&>(args)...);
    return detail::look_up<Index>(room);
  }

  constexpr void make_from(const variant_storage &other) noexcept(
      (is_nothrow_constructible_v<T, const T &> && ...)) {
    other.with_index([&](auto at) {
      constexpr size_t index = decltype(at)::value;
      make<index>(detail::look_up<index>(other.room));
    });
  }
  constexpr void make_from(variant_storage &&other) noexcept(
      (is_nothrow_constructible_v<T, T> && ...)) {
    other.with_index([&](auto at) {
      constexpr size_t index = decltype(at)::value;
      make<index>(
          static_cast<type_at<index> &&>(detail::look_up<index>(other.room)));
    });
  }
  /// Swaps two values of different types, or a value with none.
  constexpr void exchange(variant_storage &other) {
    if (other.which == none) {
      other.make_from(static_cast<variant_storage &&>(*this));
      reset();
    } else {
      other.with_index([&](auto at) {
        // It isn't a variant, because GCC doesn't see which type that one has,
        // and warns of the others.
        using type = type_at<decltype(at)::value>;
        type old(static_cast<type &&>(
            detail::look_up<decltype(at)::value>(other.room)));
        other.reset();
        other.make_from(static_cast<variant_storage &&>(*this));
        reset();
        make<decltype(at)::value>(static_cast<type &&>(old));
      });
    }
  }
  constexpr void assign_from(const variant_storage &other) {
    if (other.which == none) {
      reset();
    }
    other.with_index([&](auto at) {
      constexpr size_t index = decltype(at)::value;
      assign<index>(detail::look_up<index>(other.room));
    });
  }
  constexpr void assign_from(variant_storage &&other) noexcept(
      ((is_nothrow_constructible_v<T, T> && detail::assigns_quietly<T &, T>) &&
       ...)) {
    if (other.which == none) {
      reset();
    }
    other.with_index([&](auto at) {
      constexpr size_t index = decltype(at)::value;
      auto &from = detail::look_up<index>(other.room);
      if (which == index) {
        detail::look_up<index>(room) = static_cast<type_at<index> &&>(from);
      } else {
        replace<index>(static_cast<type_at<index> &&>(from));
      }
    });
  }
  /// Gives a value to type number Index. If that may fail but a move can't, the
  /// new value is made before the old one ends.
  template <size_t Index, class From> constexpr void assign(From &&from) {
    using type = type_at<Index>;
    if (which == Index) {
      detail::look_up<Index>(room) = static_cast<From &&>(from);
    } else if constexpr (is_nothrow_constructible_v<type, From> ||
                         !is_nothrow_constructible_v<type, type>) {
      replace<Index>(static_cast<From &&>(from));
    } else {
      type made(static_cast<From &&>(from));
      replace<Index>(static_cast<type &&>(made));
    }
  }
};

// The type that a value goes to is the one that a function would be chosen for
// which takes it, among those where `T x[] = {value};` works. That leaves out
// every conversion that may lose something. GCC 10 has to be told that a bool
// loses all but one bit of a pointer.
template <class T, class From>
inline constexpr bool makes_pointer_bool =
    is_same_v<remove_cv_t<T>, bool> && is_plain_pointer<decay_t<From>>;
template <class T> struct row_of_one {
  T value[1];
};
template <size_t Index, class T, class From, class = void> struct taker {
  void take();
};
template <size_t Index, class T, class From>
struct taker<Index, T, From,
             void_t<enable_if_t<!makes_pointer_bool<T, From>>,
                    decltype(row_of_one<T>{{declval<From>()}})>> {
  integral_constant<size_t, Index> take(T);
};
template <class From, class Indices, class... T> struct takers;
template <class From, size_t... I, class... T>
struct takers<From, index_sequence<I...>, T...> : taker<I, T, From>... {
  using taker<I, T, From>::take...;
};
template <class From, class... T>
using chosen_type =
    decltype(declval<takers<From, index_sequence_for<T...>, T...> &>().take(
        declval<From>()));

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
