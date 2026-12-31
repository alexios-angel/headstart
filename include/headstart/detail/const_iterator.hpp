#ifndef HEADSTART_DETAIL_CONST_ITERATOR_HPP
#define HEADSTART_DETAIL_CONST_ITERATOR_HPP

#include "iterator_steps.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Iterators through which the elements can't be changed.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
template <input_iterator It> class basic_const_iterator;

/// What an iterator gives when its elements are only read, such as a const T &
/// in place of a T &. An element that is made for each call stays as it is.
template <indirectly_readable It>
using iter_const_reference_t =
    common_reference_t<const iter_value_t<It> &&, iter_reference_t<It>>;

namespace detail {
/// Whether an iterator doesn't let anybody change its elements.
template <class It>
concept only_reads = input_iterator<It> &&
                     same_as<iter_const_reference_t<It>, iter_reference_t<It>>;
template <class It> inline constexpr bool is_basic_const = false;
template <class It>
inline constexpr bool is_basic_const<basic_const_iterator<It>> = true;

template <indirectly_readable It>
using const_moved_reference =
    common_reference_t<const iter_value_t<It> &&, iter_rvalue_reference_t<It>>;
/// Whether there is an object behind an iterator, so that a pointer to it can
/// be given.
template <class It>
concept shows_object =
    is_lvalue_reference_v<iter_reference_t<It>> &&
    same_as<remove_cvref_t<iter_reference_t<It>>, iter_value_t<It>>;
} // namespace detail

/// Goes through the same elements as another iterator, but nobody can change
/// them through this one. const_iterator says when it is needed.
template <input_iterator It>
class basic_const_iterator : public ranges::detail_walk::along<
                                 basic_const_iterator<It>, It,
                                 ranges::detail_walk::find_strength<It>(),
                                 ranges::detail_walk::find_old_strength<It>()> {
  using steps = typename basic_const_iterator::along;
  using element = iter_const_reference_t<It>;

public:
  using iterator_concept =
      conditional_t<contiguous_iterator<It>, std::contiguous_iterator_tag,
                    typename steps::iterator_concept>;
  using value_type = iter_value_t<It>;
  using difference_type = iter_difference_t<It>;

  basic_const_iterator()
    requires default_initializable<It>
  = default;
  constexpr basic_const_iterator(It it) noexcept(
      is_nothrow_constructible_v<It, It>)
      : steps(static_cast<It &&>(it)) {}
  template <convertible_to<It> Other>
  constexpr basic_const_iterator(basic_const_iterator<Other> other)
      : steps(static_cast<basic_const_iterator<Other> &&>(other).base()) {}
  template <class Other>
    requires(!same_as<remove_cvref_t<Other>, basic_const_iterator>) &&
            convertible_to<Other, It>
  constexpr basic_const_iterator(Other &&other)
      : steps(static_cast<Other &&>(other)) {}

  /// It becomes any other iterator that only reads, such as a const T *. The
  /// first question keeps these from asking about the class itself.
  template <class Other>
    requires(!detail::is_basic_const<Other>) && detail::only_reads<Other> &&
            convertible_to<const It &, Other>
  constexpr operator Other() const & {
    return this->current;
  }
  template <class Other>
    requires(!detail::is_basic_const<Other>) && detail::only_reads<Other> &&
            convertible_to<It, Other>
  constexpr operator Other() && {
    return static_cast<It &&>(this->current);
  }

  [[nodiscard]] constexpr element operator*() const {
    return static_cast<element>(*this->current);
  }
  [[nodiscard]] constexpr const auto *operator->() const
    requires detail::shows_object<It>
  {
    if constexpr (contiguous_iterator<It>) {
      return headstart::to_address(this->current);
    } else {
      return headstart::addressof(*this->current);
    }
  }
  [[nodiscard]] constexpr element operator[](difference_type n) const
    requires random_access_iterator<It>
  {
    return static_cast<element>(this->current[n]);
  }
  [[nodiscard]] friend constexpr detail::const_moved_reference<It>
  iter_move(const basic_const_iterator &it) noexcept(
      noexcept(static_cast<detail::const_moved_reference<It>>(
          ranges::iter_move(it.current)))) {
    return static_cast<detail::const_moved_reference<It>>(
        ranges::iter_move(it.current));
  }
};

// The iterator inside may be compared with other types, such as the end of a
// range. Two of the same type are left to the base class. That is asked first,
// or the answer would depend on itself. These functions aren't friends, because
// then GCC would ask about every type that has a constant iterator inside.
template <class It, class End>
  requires(!same_as<End, basic_const_iterator<It>>) && sentinel_for<End, It>
[[nodiscard]] constexpr bool operator==(const basic_const_iterator<It> &it,
                                        const End &end) {
  return it.base() == end;
}
template <class It, class End>
  requires(!same_as<End, basic_const_iterator<It>>) &&
          sized_sentinel_for<End, It>
[[nodiscard]] constexpr iter_difference_t<It>
operator-(const basic_const_iterator<It> &it, const End &end) {
  return it.base() - end;
}
template <class End, class It>
  requires(!detail::is_basic_const<End>) && sized_sentinel_for<End, It>
[[nodiscard]] constexpr iter_difference_t<It>
operator-(const End &end, const basic_const_iterator<It> &it) {
  return end - it.base();
}

namespace detail {
/// Whether < works for them. It has a name, because clang 11 and 12 end with a
/// fault of their own when they compare its concepts to choose an operator.
template <class It, class Other> inline constexpr bool has_order_with = false;
template <random_access_iterator It, class Other>
inline constexpr bool has_order_with<It, Other> =
    totally_ordered_with<It, Other>;
} // namespace detail

// NOLINTBEGIN(bugprone-macro-parentheses): the signs are operators.
#define HEADSTART_CONST_ORDER(sign)                                            \
  template <class It, class Other>                                             \
    requires(!same_as<Other, basic_const_iterator<It>>) &&                     \
            detail::has_order_with<It, Other>                                  \
  [[nodiscard]] constexpr bool operator sign(                                  \
      const basic_const_iterator<It> &it, const Other &other) {                \
    return it.base() sign other;                                               \
  }                                                                            \
  template <class Other, class It>                                             \
    requires(!detail::is_basic_const<Other>) &&                                \
            detail::has_order_with<It, Other>                                  \
  [[nodiscard]] constexpr bool operator sign(                                  \
      const Other &other, const basic_const_iterator<It> &it) {                \
    return other sign it.base();                                               \
  }                                                                            \
  static_assert(true)
// NOLINTEND(bugprone-macro-parentheses)
HEADSTART_CONST_ORDER(<);
HEADSTART_CONST_ORDER(>);
HEADSTART_CONST_ORDER(<=);
HEADSTART_CONST_ORDER(>=);
#undef HEADSTART_CONST_ORDER
#if HEADSTART_SPACESHIP
template <class It, class Other>
  requires(!detail::is_basic_const<Other>) && detail::has_order_with<It, Other>
[[nodiscard]] constexpr auto operator<=>(const basic_const_iterator<It> &it,
                                         const Other &other)
    -> detail::three_way_of<It, Other> {
  return it.base() <=> other;
}
#endif

template <class T, common_with<T> U>
  requires input_iterator<common_type_t<T, U>>
struct common_type<basic_const_iterator<T>, U> {
  using type = basic_const_iterator<common_type_t<T, U>>;
};
template <class T, common_with<T> U>
  requires input_iterator<common_type_t<T, U>>
struct common_type<U, basic_const_iterator<T>> {
  using type = basic_const_iterator<common_type_t<T, U>>;
};
template <class T, common_with<T> U>
  requires input_iterator<common_type_t<T, U>>
struct common_type<basic_const_iterator<T>, basic_const_iterator<U>> {
  using type = basic_const_iterator<common_type_t<T, U>>;
};

/// The iterator through which the elements of an It are only read. That is It
/// itself if it doesn't let anybody change them.
template <input_iterator It>
using const_iterator =
    conditional_t<detail::only_reads<It>, It, basic_const_iterator<It>>;

namespace detail {
template <class End> struct const_end {
  using type = End;
};
template <input_iterator It> struct const_end<It> {
  using type = const_iterator<It>;
};
} // namespace detail
/// The end that belongs to a const_iterator.
template <semiregular End>
using const_sentinel = typename detail::const_end<End>::type;

template <input_iterator It>
[[nodiscard]] constexpr const_iterator<It>
make_const_iterator(It it) noexcept(is_nothrow_constructible_v<It, It>) {
  return static_cast<It &&>(it);
}
template <semiregular End>
[[nodiscard]] constexpr const_sentinel<End>
make_const_sentinel(End end) noexcept(is_nothrow_constructible_v<End, End>) {
  return static_cast<End &&>(end);
}

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
