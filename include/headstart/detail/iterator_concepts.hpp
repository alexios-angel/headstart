#ifndef HEADSTART_DETAIL_ITERATOR_CONCEPTS_HPP
#define HEADSTART_DETAIL_ITERATOR_CONCEPTS_HPP

#include "array_types.hpp"
#include "concepts.hpp"
#include "identity.hpp"
#include "iter_move.hpp"
#include "pointer_traits.hpp"
#include "range_operations.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The concepts of iterators, and of the functions that take their elements.
/// The classic algorithms don't need them, and containers neither.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
template <class It> constexpr level find_claim() {
  using traits = traits_or_itself<It>;
  if constexpr (requires { typename traits::iterator_concept; }) {
    return level_from<typename traits::iterator_concept>::value;
  } else if constexpr (requires { typename traits::iterator_category; }) {
    return level_from<typename traits::iterator_category>::value;
  } else {
    return has_plain_traits<It> ? level::random_access : level::none;
  }
}
/// Whether an iterator says of itself that it can do this. It is believed when
/// everything that this takes is there, too.
template <class It, level Least>
concept claims = detail::find_claim<It>() >= Least;

/// Whether to_address() works. Asking it would be an error when it doesn't.
template <class It>
concept has_address = is_plain_pointer<It> || traits_know_address<It> ||
                      requires(const It &it) { it.operator->(); };

template <class T>
concept has_reference = requires { typename refer<T>; };
template <class T>
concept dereferenceable = requires(T &it) {
  { *it } -> has_reference;
};
} // namespace detail

template <detail::dereferenceable It>
using iter_reference_t = decltype(*declval<It &>());
template <detail::dereferenceable It>
  requires requires(It &it) {
    { ranges::iter_move(it) } -> detail::has_reference;
  }
using iter_rvalue_reference_t = decltype(ranges::iter_move(declval<It &>()));

namespace detail {
template <class It>
concept indirectly_readable_type =
    requires(const It it) {
      typename iter_value_t<It>;
      typename iter_reference_t<It>;
      typename iter_rvalue_reference_t<It>;
      { *it } -> same_as<iter_reference_t<It>>;
      { ranges::iter_move(it) } -> same_as<iter_rvalue_reference_t<It>>;
    } && common_reference_with<iter_reference_t<It> &&, iter_value_t<It> &> &&
    common_reference_with<iter_reference_t<It> &&,
                          iter_rvalue_reference_t<It> &&> &&
    common_reference_with<iter_rvalue_reference_t<It> &&,
                          const iter_value_t<It> &>;
} // namespace detail

/// What a value can be read from: a pointer, an iterator, a unique_ptr.
template <class It>
concept indirectly_readable =
    detail::indirectly_readable_type<remove_cvref_t<It>>;
/// What a T can be written to.
template <class Out, class T>
concept indirectly_writable = requires(Out &&out, T &&value) {
  *out = static_cast<T &&>(value);
  *static_cast<Out &&>(out) = static_cast<T &&>(value);
  const_cast<const iter_reference_t<Out> &&>(*out) = static_cast<T &&>(value);
  const_cast<const iter_reference_t<Out> &&>(*static_cast<Out &&>(out)) =
      static_cast<T &&>(value);
};

/// What ++ works for.
template <class It>
concept weakly_incrementable = movable<It> && requires(It it) {
  typename iter_difference_t<It>;
  requires detail::counts_back<iter_difference_t<It>>;
  { ++it } -> same_as<It &>;
  it++;
};
/// The same, when equal ones stay equal after it.
template <class It>
concept incrementable =
    regular<It> && weakly_incrementable<It> && requires(It it) {
      { it++ } -> same_as<It>;
    };
template <class It>
concept input_or_output_iterator = requires(It it) {
  { *it } -> detail::has_reference;
} && weakly_incrementable<It>;

/// What says where a range ends.
template <class S, class It>
concept sentinel_for = semiregular<S> && input_or_output_iterator<It> &&
                       detail::equality_comparable_both_ways<S, It>;
/// Specialise it as true if two types have a - that doesn't count steps, or
/// takes more than a constant time.
template <class S, class It>
inline constexpr bool disable_sized_sentinel_for = false;
template <class S, class It>
concept sized_sentinel_for =
    sentinel_for<S, It> &&
    !disable_sized_sentinel_for<remove_cv_t<S>, remove_cv_t<It>> &&
    requires(const It &it, const S &last) {
      { last - it } -> same_as<iter_difference_t<It>>;
      { it - last } -> same_as<iter_difference_t<It>>;
    };

/// The kinds of iterators, from the weakest to the strongest.
template <class It>
concept input_iterator =
    input_or_output_iterator<It> && indirectly_readable<It> &&
    detail::claims<It, detail::level::input>;
template <class It, class T>
concept output_iterator =
    input_or_output_iterator<It> && indirectly_writable<It, T> &&
    requires(It it, T &&value) { *it++ = static_cast<T &&>(value); };
template <class It>
concept forward_iterator =
    input_iterator<It> && detail::claims<It, detail::level::forward> &&
    incrementable<It> && sentinel_for<It, It>;
template <class It>
concept bidirectional_iterator =
    forward_iterator<It> && detail::claims<It, detail::level::bidirectional> &&
    requires(It it) {
      { --it } -> same_as<It &>;
      { it-- } -> same_as<It>;
    };
template <class It>
concept random_access_iterator =
    bidirectional_iterator<It> &&
    detail::claims<It, detail::level::random_access> && totally_ordered<It> &&
    sized_sentinel_for<It, It> &&
    requires(It it, const It other, const iter_difference_t<It> n) {
      { it += n } -> same_as<It &>;
      { other + n } -> same_as<It>;
      { n + other } -> same_as<It>;
      { it -= n } -> same_as<It &>;
      { other - n } -> same_as<It>;
      { other[n] } -> same_as<iter_reference_t<It>>;
    };
template <class It>
concept contiguous_iterator =
    random_access_iterator<It> &&
    detail::claims<It, detail::level::contiguous> &&
    is_lvalue_reference_v<iter_reference_t<It>> &&
    same_as<iter_value_t<It>, remove_cvref_t<iter_reference_t<It>>> &&
    detail::has_address<It> && requires(const It &it) {
      {
        headstart::to_address(it)
      } -> same_as<remove_reference_t<iter_reference_t<It>> *>;
    };

namespace detail {
// projected<It, F> stands for an iterator whose elements are what F makes of
// those of It. A function for its elements has to take what F makes of an
// iter_value_t<It> &, and not a value of the type of that.
template <class T>
concept is_projected = requires { typename T::projected_from; };
template <class It> struct indirect_value {
  using type = iter_value_t<It> &;
};
template <is_projected It> struct indirect_value<It> {
  using type = invoke_result_t<
      typename It::projected_by &,
      typename indirect_value<typename It::projected_from>::type>;
};
template <class It> using indirect_value_t = typename indirect_value<It>::type;
} // namespace detail

template <indirectly_readable It>
using iter_common_reference_t =
    common_reference_t<iter_reference_t<It>, detail::indirect_value_t<It>>;

/// The functions that can take the elements of an iterator.
template <class F, class It>
concept indirectly_unary_invocable =
    indirectly_readable<It> && copy_constructible<F> &&
    invocable<F &, detail::indirect_value_t<It>> &&
    invocable<F &, iter_reference_t<It>> &&
    common_reference_with<invoke_result_t<F &, detail::indirect_value_t<It>>,
                          invoke_result_t<F &, iter_reference_t<It>>>;
template <class F, class It>
concept indirectly_regular_unary_invocable = indirectly_unary_invocable<F, It>;
template <class F, class It>
concept indirect_unary_predicate =
    indirectly_readable<It> && copy_constructible<F> &&
    predicate<F &, detail::indirect_value_t<It>> &&
    predicate<F &, iter_reference_t<It>>;
template <class F, class A, class B>
concept indirect_binary_predicate =
    indirectly_readable<A> && indirectly_readable<B> && copy_constructible<F> &&
    predicate<F &, detail::indirect_value_t<A>, detail::indirect_value_t<B>> &&
    predicate<F &, detail::indirect_value_t<A>, iter_reference_t<B>> &&
    predicate<F &, iter_reference_t<A>, detail::indirect_value_t<B>> &&
    predicate<F &, iter_reference_t<A>, iter_reference_t<B>>;
template <class F, class A, class B = A>
concept indirect_equivalence_relation =
    indirectly_readable<A> && indirectly_readable<B> && copy_constructible<F> &&
    equivalence_relation<F &, detail::indirect_value_t<A>,
                         detail::indirect_value_t<B>> &&
    equivalence_relation<F &, detail::indirect_value_t<A>,
                         iter_reference_t<B>> &&
    equivalence_relation<F &, iter_reference_t<A>,
                         detail::indirect_value_t<B>> &&
    equivalence_relation<F &, iter_reference_t<A>, iter_reference_t<B>>;
template <class F, class A, class B = A>
concept indirect_strict_weak_order =
    indirectly_readable<A> && indirectly_readable<B> && copy_constructible<F> &&
    strict_weak_order<F &, detail::indirect_value_t<A>,
                      detail::indirect_value_t<B>> &&
    strict_weak_order<F &, detail::indirect_value_t<A>, iter_reference_t<B>> &&
    strict_weak_order<F &, iter_reference_t<A>, detail::indirect_value_t<B>> &&
    strict_weak_order<F &, iter_reference_t<A>, iter_reference_t<B>>;

/// What a function gives for the elements of some iterators.
template <class F, class... It>
  requires(indirectly_readable<It> && ...) &&
              invocable<F, iter_reference_t<It>...>
using indirect_result_t = invoke_result_t<F, iter_reference_t<It>...>;

namespace detail {
template <class It> struct projected_difference {};
template <weakly_incrementable It> struct projected_difference<It> {
  using difference_type = iter_difference_t<It>;
};
template <class It, class F> struct projection {
  // It is inside of another class so that a call doesn't look for functions
  // where the type of the elements comes from.
  struct type : projected_difference<It> {
    using projected_from = It;
    using projected_by = F;
    using value_type = remove_cvref_t<indirect_result_t<F &, It>>;
    indirect_result_t<F &, It> operator*() const;
  };
};
} // namespace detail
/// Only a type: what an algorithm sees that calls a projection first.
template <indirectly_readable It, indirectly_regular_unary_invocable<It> F>
using projected = typename detail::projection<It, F>::type;
/// What a projection makes of a value of an iterator. An algorithm looks for a
/// value of this type if its caller only writes {...}.
template <indirectly_readable It, indirectly_regular_unary_invocable<It> F>
using projected_value_t =
    remove_cvref_t<invoke_result_t<F &, iter_value_t<It> &>>;

/// Whether elements can be moved or copied from one iterator to another, also
/// if some of them are kept in an object meanwhile.
template <class In, class Out>
concept indirectly_movable =
    indirectly_readable<In> &&
    indirectly_writable<Out, iter_rvalue_reference_t<In>>;
template <class In, class Out>
concept indirectly_movable_storable =
    indirectly_movable<In, Out> && indirectly_writable<Out, iter_value_t<In>> &&
    movable<iter_value_t<In>> &&
    constructible_from<iter_value_t<In>, iter_rvalue_reference_t<In>> &&
    assignable_from<iter_value_t<In> &, iter_rvalue_reference_t<In>>;
template <class In, class Out>
concept indirectly_copyable =
    indirectly_readable<In> && indirectly_writable<Out, iter_reference_t<In>>;
template <class In, class Out>
concept indirectly_copyable_storable =
    indirectly_copyable<In, Out> &&
    indirectly_writable<Out, iter_value_t<In> &> &&
    indirectly_writable<Out, const iter_value_t<In> &> &&
    indirectly_writable<Out, iter_value_t<In> &&> &&
    indirectly_writable<Out, const iter_value_t<In> &&> &&
    copyable<iter_value_t<In>> &&
    constructible_from<iter_value_t<In>, iter_reference_t<In>> &&
    assignable_from<iter_value_t<In> &, iter_reference_t<In>>;

namespace ranges {
namespace detail_iter_swap {
// It hides the object below, because only an iterator's own is wanted here.
template <class A, class B> void iter_swap(A, B) = delete;
template <class A, class B>
concept swaps_itself = (detail_swap::is_class_or_enum<remove_cvref_t<A>> ||
                        detail_swap::is_class_or_enum<remove_cvref_t<B>>) &&
                       requires(A &&a, B &&b) {
                         iter_swap(static_cast<A &&>(a), static_cast<B &&>(b));
                       };
template <class A, class B>
concept swaps_elements =
    indirectly_readable<A> && indirectly_readable<B> &&
    swappable_with<iter_reference_t<A>, iter_reference_t<B>>;
template <class A, class B>
concept exchanges =
    indirectly_movable_storable<A, B> && indirectly_movable_storable<B, A>;

struct swapper {
  template <class A, class B>
    requires swaps_itself<A, B>
  constexpr void operator()(A &&a, B &&b) const
      noexcept(noexcept(iter_swap(static_cast<A &&>(a),
                                  static_cast<B &&>(b)))) {
    static_cast<void>(iter_swap(static_cast<A &&>(a), static_cast<B &&>(b)));
  }
  template <class A, class B>
    requires(!swaps_itself<A, B>) && swaps_elements<A, B>
  constexpr void operator()(A &&a, B &&b) const
      noexcept(noexcept(ranges::swap(*static_cast<A &&>(a),
                                     *static_cast<B &&>(b)))) {
    if constexpr (is_bounded_array_v<remove_reference_t<iter_reference_t<A>>>) {
      // *a and *b, as in swap_places().
      ranges::swap((&*a)[0], (&*b)[0]);
    } else {
      ranges::swap(*static_cast<A &&>(a), *static_cast<B &&>(b));
    }
  }
  template <class A, class B>
    requires(!swaps_itself<A, B>) && (!swaps_elements<A, B>) && exchanges<A, B>
  constexpr void operator()(A &&a, B &&b) const
      noexcept(noexcept(iter_value_t<B>(ranges::iter_move(b))) &&
               noexcept(*b = ranges::iter_move(a)) &&
               noexcept(*static_cast<A &&>(a) = declval<iter_value_t<B>>())) {
    iter_value_t<B> old(ranges::iter_move(b));
    *b = ranges::iter_move(a);
    *static_cast<A &&>(a) = static_cast<iter_value_t<B> &&>(old);
  }
};
} // namespace detail_iter_swap
inline namespace functions {
/// Exchanges the elements behind two iterators.
inline constexpr detail_iter_swap::swapper iter_swap{};
} // namespace functions
} // namespace ranges

template <class A, class B = A>
concept indirectly_swappable =
    indirectly_readable<A> && indirectly_readable<B> &&
    requires(const A a, const B b) {
      ranges::iter_swap(a, a);
      ranges::iter_swap(b, b);
      ranges::iter_swap(a, b);
      ranges::iter_swap(b, a);
    };
template <class A, class B, class F, class ByA = identity, class ByB = identity>
concept indirectly_comparable =
    indirect_binary_predicate<F, projected<A, ByA>, projected<B, ByB>>;

/// What the algorithms need that change places, merge and sort.
template <class It>
concept permutable =
    forward_iterator<It> && indirectly_movable_storable<It, It> &&
    indirectly_swappable<It, It>;
template <class A, class B, class Out, class Compare = ranges::less,
          class ByA = identity, class ByB = identity>
concept mergeable =
    input_iterator<A> && input_iterator<B> && weakly_incrementable<Out> &&
    indirectly_copyable<A, Out> && indirectly_copyable<B, Out> &&
    indirect_strict_weak_order<Compare, projected<A, ByA>, projected<B, ByB>>;
template <class It, class Compare = ranges::less, class By = identity>
concept sortable =
    permutable<It> && indirect_strict_weak_order<Compare, projected<It, By>>;

// What the iterators of C++17 need for these concepts is here, so that they
// don't have to know them.
template <class It> class move_iterator;
template <class It, class Other>
  requires(!sized_sentinel_for<It, Other>)
inline constexpr bool
    disable_sized_sentinel_for<reverse_iterator<It>, reverse_iterator<Other>> =
        true;
template <class It, class Other>
  requires(!sized_sentinel_for<It, Other>)
inline constexpr bool
    disable_sized_sentinel_for<move_iterator<It>, move_iterator<Other>> = true;

template <class It, indirectly_swappable<It> Other>
constexpr void
iter_swap(const reverse_iterator<It> &a,
          const reverse_iterator<Other>
              &b) noexcept(is_nothrow_constructible_v<It, const It &> &&
                           is_nothrow_constructible_v<Other, const Other &> &&
                           noexcept(ranges::iter_swap(--declval<It &>(),
                                                      --declval<Other &>()))) {
  It before_a = a.base();
  Other before_b = b.base();
  ranges::iter_swap(--before_a, --before_b);
}
template <class It, indirectly_swappable<It> Other>
constexpr void
iter_swap(const move_iterator<It> &a, const move_iterator<Other> &b) noexcept(
    noexcept(ranges::iter_swap(a.base(), b.base()))) {
  ranges::iter_swap(a.base(), b.base());
}

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
