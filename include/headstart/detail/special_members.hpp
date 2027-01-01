#ifndef HEADSTART_DETAIL_SPECIAL_MEMBERS_HPP
#define HEADSTART_DETAIL_SPECIAL_MEMBERS_HPP

#include "destructible.hpp"
#include "swap.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Copying, moving and ending of types that hold another one that may be
/// missing: optional, expected and variant. If the inner types are only bytes
/// to the compiler, so is the outer one, and nothing here is used.
///
/// The Base has the data and four functions: make_from(other) begins the
/// content of an empty object, assign_from(other) changes it, both for a
/// const Base & and a Base &&, and reset() ends it. Base(unmade{}) is empty.
///
/// C++20 could say this with `requires`, but clang can only since version 16.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

// Say to a constructor that there is no content yet, or that a function or
// another object gives it.
struct unmade {};
struct from_call {};
struct from_other {};

/// Whether a union is changed by writing all of it, which is possible in
/// constants of C++17, too.
template <class Union>
inline constexpr bool is_written_whole =
    __is_trivially_copyable(Union) && __is_assignable(Union &, Union);

/// How something is done: as its bytes are, by a function, or not at all.
enum class way { bytes, by_hand, never };
constexpr way choose_way(bool possible, bool as_bytes) noexcept {
  return !possible ? way::never : as_bytes ? way::bytes : way::by_hand;
}

template <class Base> struct ends_by_hand : Base {
  using Base::Base;
  ends_by_hand() = default;
  ends_by_hand(const ends_by_hand &) = default;
  ends_by_hand(ends_by_hand &&) = default;
  ends_by_hand &operator=(const ends_by_hand &) = default;
  ends_by_hand &operator=(ends_by_hand &&) = default;
  HEADSTART_CONSTEXPR20 ~ends_by_hand() { this->reset(); }
};

template <class Base, way> struct copying : Base {
  using Base::Base;
  copying() = default;
  HEADSTART_CONSTEXPR20 copying(const copying &other) noexcept(
      noexcept(declval<Base &>().make_from(declval<const Base &>())))
      : Base(unmade{}) {
    this->make_from(static_cast<const Base &>(other));
  }
  copying(copying &&) = default;
  copying &operator=(const copying &) = default;
  copying &operator=(copying &&) = default;
};
template <class Base, way> struct moving : Base {
  using Base::Base;
  moving() = default;
  moving(const moving &) = default;
  HEADSTART_CONSTEXPR20 moving(moving &&other) noexcept(
      noexcept(declval<Base &>().make_from(declval<Base>())))
      : Base(unmade{}) {
    this->make_from(static_cast<Base &&>(other));
  }
  moving &operator=(const moving &) = default;
  moving &operator=(moving &&) = default;
};

template <class Base, way> struct copy_assigning : Base {
  using Base::Base;
  copy_assigning() = default;
  copy_assigning(const copy_assigning &) = default;
  copy_assigning(copy_assigning &&) = default;
  HEADSTART_CONSTEXPR20 copy_assigning &
  operator=(const copy_assigning &other) noexcept(
      noexcept(declval<Base &>().assign_from(declval<const Base &>()))) {
    this->assign_from(static_cast<const Base &>(other));
    return *this;
  }
  copy_assigning &operator=(copy_assigning &&) = default;
};
template <class Base> struct copy_assigning<Base, way::never> : Base {
  using Base::Base;
  copy_assigning() = default;
  copy_assigning(const copy_assigning &) = default;
  copy_assigning(copy_assigning &&) = default;
  copy_assigning &operator=(const copy_assigning &) = delete;
  copy_assigning &operator=(copy_assigning &&) = default;
};

template <class Base, way> struct move_assigning : Base {
  using Base::Base;
  move_assigning() = default;
  move_assigning(const move_assigning &) = default;
  move_assigning(move_assigning &&) = default;
  move_assigning &operator=(const move_assigning &) = default;
  HEADSTART_CONSTEXPR20 move_assigning &
  operator=(move_assigning &&other) noexcept(
      noexcept(declval<Base &>().assign_from(declval<Base>()))) {
    this->assign_from(static_cast<Base &&>(other));
    return *this;
  }
};

// A move falls back to the copy, if there is one.
template <class Base> struct move_assigning<Base, way::never> : Base {
  using Base::Base;
  move_assigning() = default;
  move_assigning(const move_assigning &) = default;
  move_assigning(move_assigning &&) = default;
  move_assigning &operator=(const move_assigning &) = default;
};

/// Adds a layer to a Base only where something is done by hand.
template <way> struct add_layer {
  template <template <class, way> class Layer, class Base, way Way>
  using to = Layer<Base, Way>;
};
template <> struct add_layer<way::bytes> {
  template <template <class, way> class, class Base, way> using to = Base;
};

/// What a list of types can do together.
template <class... T> struct members_of {
  static constexpr bool all_end = (ends_as_bytes<T> && ...);
  static constexpr way copy =
      detail::choose_way((__is_constructible(T, const T &) && ...),
                         (__is_trivially_constructible(T, const T &) && ...));
  static constexpr way move =
      detail::choose_way((__is_constructible(T, T) && ...),
                         (__is_trivially_constructible(T, T) && ...));
  static constexpr way copy_assign = detail::choose_way(
      copy != way::never && (__is_assignable(T &, const T &) && ...),
      copy == way::bytes && all_end &&
          (__is_trivially_assignable(T &, const T &) && ...));
  static constexpr way move_assign =
      detail::choose_way(move != way::never && (__is_assignable(T &, T) && ...),
                         move == way::bytes && all_end &&
                             (__is_trivially_assignable(T &, T) && ...));
};

/// What ends the content goes around all other layers. If a copy throws, the
/// layers below it end, and there is no content yet that one could end.
template <class Base, class Members, bool = Members::all_end>
struct with_members {
  using ends = Base;
};
template <class Base, class Members> struct with_members<Base, Members, false> {
  using ends = ends_by_hand<Base>;
};
// A type that can't be copied or moved is so without a layer, but its
// assignment has to be taken away where the bytes alone would allow it.
template <class Base, class Members>
using copied_and_moved = typename add_layer<Members::move_assign>::template to<
    move_assigning,
    typename add_layer<Members::copy_assign>::template to<
        copy_assigning,
        typename add_layer<Members::move == way::never ? way::bytes
                                                       : Members::move>::
            template to<
                moving,
                typename add_layer<
                    Members::copy == way::never ? way::bytes : Members::copy>::
                    template to<copying, Base, Members::copy>,
                Members::move>,
        Members::copy_assign>,
    Members::move_assign>;
/// The Base with all its layers.
template <class Base, class Members>
using special_members =
    typename with_members<copied_and_moved<Base, Members>, Members>::ends;

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
