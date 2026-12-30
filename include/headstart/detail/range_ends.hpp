#ifndef HEADSTART_DETAIL_RANGE_ENDS_HPP
#define HEADSTART_DETAIL_RANGE_ENDS_HPP

#include "iterator_concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Where a range begins and ends, and how long it is: ranges::begin, end, size
/// and the like. A range is an array, or a type with members of these names or
/// with functions beside it.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
template <class Char, class Traits> class basic_string_view;
template <class T, size_t Extent> class span;

namespace ranges {

/// Specialise it as true for a type whose iterators may outlive its objects,
/// such as a view of something else.
template <class T> inline constexpr bool enable_borrowed_range = false;
template <class Char, class Traits>
inline constexpr bool enable_borrowed_range<basic_string_view<Char, Traits>> =
    true;
template <class T, size_t Extent>
inline constexpr bool enable_borrowed_range<span<T, Extent>> = true;
/// Specialise it as true for a type with a size() that means something else, or
/// that takes too long.
template <class T> inline constexpr bool disable_sized_range = false;

namespace detail_ends {
/// Whether the iterators of an argument are still good behind the call.
template <class T>
concept lasts =
    is_lvalue_reference_v<T> || enable_borrowed_range<remove_cvref_t<T>>;
template <class T>
concept is_own_type = detail_swap::is_class_or_enum<remove_cvref_t<T>>;

// A range that is a class or an enum has a member t.name(), or a function
// name(t) beside it. What they give has to pass a test. The first line hides
// the object of the same name below, as only the functions beside the type are
// wanted. See iter_move.hpp for why it isn't deleted.
// NOLINTBEGIN(bugprone-macro-parentheses): they are names.
#define HEADSTART_RANGE_ACCESS(name, test)                                     \
  void name();                                                                 \
  template <class T>                                                           \
  concept member_##name = requires(T &t) {                                     \
    { t.name() } -> test<T>;                                                   \
  };                                                                           \
  template <class T>                                                           \
  concept function_##name =                                                    \
      is_own_type<T> && !member_##name<T> && requires(T &t) {                  \
        { name(t) } -> test<T>;                                                \
      };                                                                       \
  static_assert(true)
/// Defines the two functions that call them. They aren't in a base class,
/// because clang 11 to 15 would hide them behind others that take a T &&.
#define HEADSTART_RANGE_CALLS(name)                                            \
  template <class T>                                                           \
    requires member_                                                           \
  ##name<T> [[nodiscard]] constexpr auto operator()(T &&t)                     \
      const noexcept(noexcept(decay_t<decltype(t.name())>(t.name())))          \
          ->decay_t<decltype(t.name())> {                                      \
    return t.name();                                                           \
  }                                                                            \
  template <class T>                                                           \
    requires function_                                                         \
  ##name<T> [[nodiscard]] constexpr auto operator()(T &&t)                     \
      const noexcept(noexcept(decay_t<decltype(name(t))>(name(t))))            \
          ->decay_t<decltype(name(t))> {                                       \
    return name(t);                                                            \
  }                                                                            \
  static_assert(true)
// NOLINTEND(bugprone-macro-parentheses)

template <class It, class T>
concept begins = lasts<T> && input_or_output_iterator<decay_t<It>>;
HEADSTART_RANGE_ACCESS(begin, begins);
struct beginner {
  HEADSTART_RANGE_CALLS(begin);
  template <class T>
    requires requires { sizeof(T); }
  [[nodiscard]] constexpr T *operator()(T (&array)[]) const noexcept {
    return array;
  }
  template <class T, size_t N>
    requires requires { sizeof(T); }
  [[nodiscard]] constexpr T *operator()(T (&array)[N]) const noexcept {
    return array;
  }
  template <class T> void operator()(T (&&)[]) const = delete;
  template <class T, size_t N> void operator()(T (&&)[N]) const = delete;
};
} // namespace detail_ends
inline namespace functions {
/// Where a range begins.
inline constexpr detail_ends::beginner begin{};
} // namespace functions
template <class T> using iterator_t = decltype(ranges::begin(declval<T &>()));

namespace detail_ends {
template <class S, class T>
concept ends = lasts<T> && sentinel_for<decay_t<S>, iterator_t<T>>;
HEADSTART_RANGE_ACCESS(end, ends);
struct ender {
  HEADSTART_RANGE_CALLS(end);
  template <class T, size_t N>
    requires requires { sizeof(T); }
  [[nodiscard]] constexpr T *operator()(T (&array)[N]) const noexcept {
    return array + N;
  }
  template <class T, size_t N> void operator()(T (&&)[N]) const = delete;
};
} // namespace detail_ends
inline namespace functions {
/// Where a range ends.
inline constexpr detail_ends::ender end{};
} // namespace functions

namespace detail_ends {
/// Whether a range can be gone through from the back with what it has.
template <class T>
concept turns_round = lasts<T> && requires(T &t) {
  { ranges::begin(t) } -> bidirectional_iterator;
  { ranges::end(t) } -> same_as<iterator_t<T>>;
};
HEADSTART_RANGE_ACCESS(rbegin, begins);
struct back_beginner {
  HEADSTART_RANGE_CALLS(rbegin);
  template <class T>
    requires(!member_rbegin<T>) && (!function_rbegin<T>) && turns_round<T>
  [[nodiscard]] constexpr reverse_iterator<iterator_t<T>>
  operator()(T &&t) const noexcept(noexcept(ranges::end(t))) {
    return reverse_iterator<iterator_t<T>>(ranges::end(t));
  }
};
} // namespace detail_ends
inline namespace functions {
/// Where a range begins from the back.
inline constexpr detail_ends::back_beginner rbegin{};
} // namespace functions

namespace detail_ends {
template <class S, class T>
concept ends_back =
    lasts<T> &&
    sentinel_for<decay_t<S>, decltype(ranges::rbegin(declval<T &>()))>;
HEADSTART_RANGE_ACCESS(rend, ends_back);
struct back_ender {
  HEADSTART_RANGE_CALLS(rend);
  template <class T>
    requires(!member_rend<T>) && (!function_rend<T>) && turns_round<T>
  [[nodiscard]] constexpr reverse_iterator<iterator_t<T>>
  operator()(T &&t) const noexcept(noexcept(ranges::begin(t))) {
    return reverse_iterator<iterator_t<T>>(ranges::begin(t));
  }
};
} // namespace detail_ends
inline namespace functions {
/// Where a range ends from the back.
inline constexpr detail_ends::back_ender rend{};
} // namespace functions

namespace detail_ends {
template <class Size, class T>
concept counts =
    !disable_sized_range<remove_cvref_t<T>> &&
    detail::is_integer<decay_t<Size>> && !same_as<decay_t<Size>, bool>;
HEADSTART_RANGE_ACCESS(size, counts);
template <class T>
concept knows_distance = requires(T &t) {
  { ranges::begin(t) } -> forward_iterator;
  { ranges::end(t) } -> sized_sentinel_for<iterator_t<T>>;
};
template <class T>
using unsigned_distance = detail::unsigned_of<iter_difference_t<iterator_t<T>>>;
struct sizer {
  HEADSTART_RANGE_CALLS(size);
  template <class T, size_t N>
  [[nodiscard]] constexpr size_t operator()(const T (&)[N]) const noexcept {
    return N;
  }
  template <is_own_type T>
    requires(!member_size<T>) && (!function_size<T>) && knows_distance<T>
  [[nodiscard]] constexpr unsigned_distance<T> operator()(T &&t) const
      noexcept(noexcept(ranges::end(t) - ranges::begin(t))) {
    return static_cast<unsigned_distance<T>>(ranges::end(t) - ranges::begin(t));
  }
};
} // namespace detail_ends
inline namespace functions {
/// How many elements a range has, if it can say so at once.
inline constexpr detail_ends::sizer size{};
} // namespace functions

namespace detail_ends {
template <class T>
concept has_size = requires(T &t) { ranges::size(t); };
template <class T>
using signed_size = typename detail::sign_pair<decltype(ranges::size(
    declval<T &>()))>::with_sign;
struct signed_sizer {
  template <has_size T>
  [[nodiscard]] constexpr auto operator()(T &&t) const
      noexcept(noexcept(ranges::size(t)))
          -> conditional_t<(sizeof(ptrdiff_t) > sizeof(signed_size<T>)),
                           ptrdiff_t, signed_size<T>> {
    return static_cast<
        conditional_t<(sizeof(ptrdiff_t) > sizeof(signed_size<T>)), ptrdiff_t,
                      signed_size<T>>>(ranges::size(t));
  }
};

template <class T>
concept member_empty = requires(T &t) { static_cast<bool>(t.empty()); };
template <class T>
concept compares_ends = requires(T &t) {
  { ranges::begin(t) } -> forward_iterator;
  static_cast<bool>(ranges::begin(t) == ranges::end(t));
};
struct empty_asker {
  template <member_empty T>
  [[nodiscard]] constexpr bool operator()(T &&t) const
      noexcept(noexcept(static_cast<bool>(t.empty()))) {
    return static_cast<bool>(t.empty());
  }
  template <has_size T>
    requires(!member_empty<T>)
  [[nodiscard]] constexpr bool operator()(T &&t) const
      noexcept(noexcept(ranges::size(t))) {
    return ranges::size(t) == 0;
  }
  template <compares_ends T>
    requires(!member_empty<T>) && (!has_size<T>)
  [[nodiscard]] constexpr bool operator()(T &&t) const
      noexcept(noexcept(static_cast<bool>(ranges::begin(t) ==
                                          ranges::end(t)))) {
    return static_cast<bool>(ranges::begin(t) == ranges::end(t));
  }
};

template <class T> inline constexpr bool is_object_pointer = false;
template <class T>
inline constexpr bool is_object_pointer<T *> = detail::is_object_type<T>;
template <class T>
concept member_data = lasts<T> && requires(T &t) {
  requires is_object_pointer<decay_t<decltype(t.data())>>;
};
template <class T>
concept is_in_one_piece = lasts<T> && requires(T &t) {
  { ranges::begin(t) } -> contiguous_iterator;
};
struct data_getter {
  template <member_data T>
  [[nodiscard]] constexpr auto operator()(T &&t) const
      noexcept(noexcept(t.data())) -> decay_t<decltype(t.data())> {
    return t.data();
  }
  template <is_in_one_piece T>
    requires(!member_data<T>)
  [[nodiscard]] constexpr auto operator()(T &&t) const
      noexcept(noexcept(ranges::begin(t)))
          -> remove_reference_t<iter_reference_t<iterator_t<T>>> * {
    return headstart::to_address(ranges::begin(t));
  }
};
} // namespace detail_ends
inline namespace functions {
/// The same as a number that has a sign.
inline constexpr detail_ends::signed_sizer ssize{};
/// Whether a range has no elements.
inline constexpr detail_ends::empty_asker empty{};
/// The first element of a range that is in one piece, as a pointer.
inline constexpr detail_ends::data_getter data{};
} // namespace functions

/// The same for a range that is only read.
namespace detail_ends {
template <class T>
using read_only = conditional_t<is_lvalue_reference_v<T>,
                                const remove_reference_t<T> &, const T &&>;
#define HEADSTART_CONST_RANGE_ACCESS(name, inner)                              \
  struct name {                                                                \
    template <class T>                                                         \
    [[nodiscard]] constexpr auto operator()(T &&t) const                       \
        noexcept(noexcept(ranges::inner(static_cast<read_only<T>>(t))))        \
            -> decltype(ranges::inner(static_cast<read_only<T>>(t))) {         \
      return ranges::inner(static_cast<read_only<T>>(t));                      \
    }                                                                          \
  }
HEADSTART_CONST_RANGE_ACCESS(cbegin, begin);
HEADSTART_CONST_RANGE_ACCESS(cend, end);
HEADSTART_CONST_RANGE_ACCESS(crbegin, rbegin);
HEADSTART_CONST_RANGE_ACCESS(crend, rend);
HEADSTART_CONST_RANGE_ACCESS(cdata, data);
} // namespace detail_ends
inline namespace functions {
inline constexpr detail_ends::cbegin cbegin{};
inline constexpr detail_ends::cend cend{};
inline constexpr detail_ends::crbegin crbegin{};
inline constexpr detail_ends::crend crend{};
inline constexpr detail_ends::cdata cdata{};
} // namespace functions
#undef HEADSTART_RANGE_ACCESS
#undef HEADSTART_RANGE_CALLS
#undef HEADSTART_CONST_RANGE_ACCESS

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
