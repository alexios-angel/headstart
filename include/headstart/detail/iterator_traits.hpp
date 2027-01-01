#ifndef HEADSTART_DETAIL_ITERATOR_TRAITS_HPP
#define HEADSTART_DETAIL_ITERATOR_TRAITS_HPP

#include "arithmetic.hpp"
#include "decay.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What is known about an iterator: its types, and what it can do.

// Iterators of std work here, and ours in std, so the tags of std have to be
// named. They are complete only in a program that reads <iterator>.
HEADSTART_BEGIN_STD
struct output_iterator_tag;
struct input_iterator_tag;
struct forward_iterator_tag;
struct bidirectional_iterator_tag;
struct random_access_iterator_tag;
#if HEADSTART_STANDARD > 201703L
struct contiguous_iterator_tag;
#endif
HEADSTART_END_STD

namespace headstart {
inline namespace HEADSTART_ABI {

/// What an iterator can do, as a type. The tags of std mean the same here.
struct output_iterator_tag {};
struct input_iterator_tag {};
struct forward_iterator_tag : input_iterator_tag {};
struct bidirectional_iterator_tag : forward_iterator_tag {};
struct random_access_iterator_tag : bidirectional_iterator_tag {};
struct contiguous_iterator_tag : random_access_iterator_tag {};

namespace detail {
/// What an iterator can do, as a number: `level_of<It> >=
/// level::forward`.
enum class level {
  none,
  output,
  input,
  forward,
  bidirectional,
  random_access,
  contiguous,
};

/// Our tag in place of the same one of std. Any other type stays.
template <class Tag> struct own_tag {
  using type = Tag;
};
/// A tag of our own user may derive from one of these. It is as strong as the
/// closest one.
integral_constant<level, level::none> level_of_tag(const void *);
#define HEADSTART_ITERATOR_TAG(name)                                           \
  integral_constant<level, level::name> level_of_tag(                          \
      const name##_iterator_tag *);                                            \
  integral_constant<level, level::name> level_of_tag(                          \
      const std::name##_iterator_tag *);                                       \
  template <> struct own_tag<std::name##_iterator_tag> {                       \
    using type = name##_iterator_tag;                                          \
  }
HEADSTART_ITERATOR_TAG(output);
HEADSTART_ITERATOR_TAG(input);
HEADSTART_ITERATOR_TAG(forward);
HEADSTART_ITERATOR_TAG(bidirectional);
HEADSTART_ITERATOR_TAG(random_access);
#if HEADSTART_STANDARD > 201703L
HEADSTART_ITERATOR_TAG(contiguous);
#else
integral_constant<level, level::contiguous>
level_of_tag(const contiguous_iterator_tag *);
#endif

/// The tag of std for an iterator of ours, with which it works there, too.
template <level S>
using std_tag = conditional_t<
    S >= level::random_access, std::random_access_iterator_tag,
    conditional_t<S == level::bidirectional, std::bidirectional_iterator_tag,
                  conditional_t<S == level::forward, std::forward_iterator_tag,
                                std::input_iterator_tag>>>;

template <class It, class = void> struct pointer_member {
  using type = void;
};
template <class It> struct pointer_member<It, void_t<typename It::pointer>> {
  using type = typename It::pointer;
};

template <class It> using iter_reference = decltype(*declval<It &>());

#if HEADSTART_MSVC
#pragma warning(push)
#pragma warning(disable : 4180) // A const function: that is what is asked here.
#endif
/// Whether a type is one of an object, to which a pointer is an iterator. void
/// and functions aren't.
template <class T>
inline constexpr bool is_object_type =
    is_const_v<const T> && !is_same_v<const volatile T, const volatile void>;
#if HEADSTART_MSVC
#pragma warning(pop)
#endif
} // namespace detail

#if HEADSTART_CONCEPTS
namespace detail {
template <class T>
concept is_object = is_object_type<T>;
template <class T>
concept names_difference = requires { typename T::difference_type; };
template <class T>
concept names_value = requires { typename T::value_type; };
template <class T>
concept names_element = requires { typename T::element_type; };
template <class T>
concept subtracts =
    requires(const T &a) { requires is_integer<decltype(a - a)>; };
template <class T> inline constexpr bool is_row = false;
template <class T> inline constexpr bool is_row<T[]> = true;
template <class T, size_t N> inline constexpr bool is_row<T[N]> = true;
template <class T>
concept is_array_type = is_row<T>;
template <class> struct value_if_object {};
template <is_object T> struct value_if_object<T> {
  using value_type = remove_cv_t<T>;
};
} // namespace detail

/// The type of a distance between two places. Specialise it for a type that has
/// no member of this name.
template <class> struct incrementable_traits {};
template <detail::is_object T> struct incrementable_traits<T *> {
  using difference_type = ptrdiff_t;
};
template <class T>
struct incrementable_traits<const T> : incrementable_traits<T> {};
template <detail::names_difference T> struct incrementable_traits<T> {
  using difference_type = typename T::difference_type;
};
template <class T>
  requires(!detail::names_difference<T>) && detail::subtracts<T>
struct incrementable_traits<T> {
  using difference_type =
      typename detail::sign_pair<decltype(declval<const T &>() -
                                          declval<const T &>())>::with_sign;
};

/// The type of the values that can be read from a place. Specialise it for a
/// type that has no member of this name.
template <class> struct indirectly_readable_traits {};
template <class T>
struct indirectly_readable_traits<T *> : detail::value_if_object<T> {};
template <detail::is_array_type T> struct indirectly_readable_traits<T> {
  using value_type = remove_cvref_t<detail::iter_reference<T>>;
};
template <class T>
struct indirectly_readable_traits<const T> : indirectly_readable_traits<T> {};
template <detail::names_value T>
struct indirectly_readable_traits<T>
    : detail::value_if_object<typename T::value_type> {};
template <detail::names_element T>
struct indirectly_readable_traits<T>
    : detail::value_if_object<typename T::element_type> {};
// A type may have both names if they mean the same.
template <detail::names_value T>
  requires detail::names_element<T>
struct indirectly_readable_traits<T>
    : detail::value_if_object<
          conditional_t<is_same_v<remove_cv_t<typename T::value_type>,
                                  remove_cv_t<typename T::element_type>>,
                        typename T::value_type, void>> {};

namespace detail {
// Since C++20 an iterator needn't name all its types. They are then found out
// from what it can do. The standard asks here for whole concepts, such as
// copyable and totally_ordered. Their header costs more than this one, so only
// the operators are asked for that make a difference.
template <class T> using refer = T &;
template <class T, class U>
concept is_the_same = is_same_v<T, U>;
template <class It>
concept steps = is_constructible_v<It, const It &> &&
                __is_assignable(It &, const It &) && requires(It it) {
                  typename refer<decltype(*it)>;
                  typename refer<decltype(*it++)>;
                  { ++it } -> is_the_same<It &>;
                };
template <class Difference>
concept counts_back = is_integer<Difference> && has_sign<Difference>;
template <class It>
concept reads = steps<It> && requires(const It &a) {
  typename indirectly_readable_traits<It>::value_type;
  requires counts_back<typename incrementable_traits<It>::difference_type>;
  static_cast<bool>(a == a);
  static_cast<bool>(a != a);
};
template <class It>
concept steps_twice = is_constructible_v<It> && requires(It it) {
  requires is_convertible_v<decltype(it++), const It &>;
  { *it++ } -> is_the_same<iter_reference<It>>;
};
template <class It>
concept steps_back = requires(It it) {
  { --it } -> is_the_same<It &>;
  requires is_convertible_v<decltype(it--), const It &>;
  { *it-- } -> is_the_same<iter_reference<It>>;
};
template <class It, class Difference>
concept jumps = requires(It it, const It &a, const Difference n) {
  static_cast<bool>(a < a);
  static_cast<bool>(a >= a);
  { it += n } -> is_the_same<It &>;
  { it -= n } -> is_the_same<It &>;
  { a + n } -> is_the_same<It>;
  { n + a } -> is_the_same<It>;
  { a - n } -> is_the_same<It>;
  { a - a } -> is_the_same<Difference>;
  requires is_convertible_v<decltype(a[n]), iter_reference<It>>;
};

/// What the operators of an iterator can do.
template <reads It> constexpr level find_ability() {
  using difference = typename incrementable_traits<It>::difference_type;
  if constexpr (!steps_twice<It>) {
    return level::input;
  } else if constexpr (!steps_back<It>) {
    return level::forward;
  } else {
    return jumps<It, difference> ? level::random_access : level::bidirectional;
  }
}
/// Whether there is an object behind an iterator, and not only a value.
template <class It>
concept gives_objects =
    is_reference_v<iter_reference<It>> &&
    is_same_v<remove_cvref_t<iter_reference<It>>,
              typename indirectly_readable_traits<It>::value_type>;
template <class It> constexpr auto find_category() {
  if constexpr (requires { typename It::iterator_category; }) {
    return own_tag<typename It::iterator_category>();
  } else if constexpr (gives_objects<It>) {
    return own_tag<std_tag<detail::find_ability<It>()>>();
  } else {
    return own_tag<input_iterator_tag>();
  }
}
template <class It> constexpr auto find_pointer() {
  if constexpr (requires { typename It::pointer; }) {
    return type_identity<typename It::pointer>();
  } else if constexpr (requires(It &it) { it.operator->(); }) {
    return type_identity<decltype(declval<It &>().operator->())>();
  } else {
    return type_identity<void>();
  }
}
template <class It> constexpr auto find_reference() {
  if constexpr (requires { typename It::reference; }) {
    return type_identity<typename It::reference>();
  } else {
    return type_identity<iter_reference<It>>();
  }
}
template <class It> constexpr auto find_difference() {
  if constexpr (requires {
                  typename incrementable_traits<It>::difference_type;
                }) {
    return type_identity<typename incrementable_traits<It>::difference_type>();
  } else {
    return type_identity<void>();
  }
}

template <class It> struct found_traits {};
template <steps It> struct found_traits<It> {
  using iterator_category = output_iterator_tag;
  using value_type = void;
  using difference_type =
      typename decltype(detail::find_difference<It>())::type;
  using pointer = void;
  using reference = void;
};
template <steps It>
  requires reads<It>
struct found_traits<It> {
  using iterator_category =
      typename decltype(detail::find_category<It>())::type;
  using value_type = typename indirectly_readable_traits<It>::value_type;
  using difference_type = typename incrementable_traits<It>::difference_type;
  using pointer = typename decltype(detail::find_pointer<It>())::type;
  using reference = typename decltype(detail::find_reference<It>())::type;
};
} // namespace detail
#else
namespace detail {
template <class It> struct found_traits {};
} // namespace detail
#endif

namespace detail {
template <class It, class = void> struct traits_of_class : found_traits<It> {};
template <class It>
struct traits_of_class<
    It, void_t<typename It::iterator_category, typename It::value_type,
               typename It::difference_type, typename It::reference>> {
  using iterator_category =
      typename own_tag<typename It::iterator_category>::type;
  using value_type = typename It::value_type;
  using difference_type = typename It::difference_type;
  using pointer = typename pointer_member<It>::type;
  using reference = typename It::reference;
};

// A pointer to void or to a function isn't an iterator.
template <class T, class = void> struct traits_of_pointer {};
template <class T> struct traits_of_pointer<T, enable_if_t<is_object_type<T>>> {
  using iterator_concept = contiguous_iterator_tag;
  using iterator_category = random_access_iterator_tag;
  using value_type = remove_cv_t<T>;
  using difference_type = ptrdiff_t;
  using pointer = T *;
  using reference = T &;
};
} // namespace detail

/// The types that belong to an iterator. There are none for other types.
template <class It> struct iterator_traits : detail::traits_of_class<It> {};
template <class T>
struct iterator_traits<T *> : detail::traits_of_pointer<T> {};

namespace detail {
template <class It> using iter_value = typename iterator_traits<It>::value_type;
template <class It>
using iter_difference = typename iterator_traits<It>::difference_type;

template <class Tag>
using level_from = decltype(detail::level_of_tag(static_cast<Tag *>(nullptr)));
template <class It, class = void>
struct find_level : integral_constant<level, level::none> {};
template <class It>
struct find_level<It, void_t<typename iterator_traits<It>::iterator_category>>
    : level_from<typename iterator_traits<It>::iterator_category> {};

/// Whether iterator_traits is ours for this type, and not a specialisation of a
/// user or the one for pointers.
template <class It>
inline constexpr bool has_plain_traits =
    __is_base_of(traits_of_class<It>, iterator_traits<It>);
/// Where the concepts of C++20 look for a tag.
template <class It>
using traits_or_itself =
    conditional_t<has_plain_traits<It>, It, iterator_traits<It>>;
template <class It, class = void> struct find_concept : find_level<It> {};
template <class It>
struct find_concept<It, void_t<typename traits_or_itself<It>::iterator_concept>>
    : level_from<typename traits_or_itself<It>::iterator_concept> {};
#if HEADSTART_CONCEPTS
template <class It>
concept says_nothing = has_plain_traits<It> && !requires {
  typename It::iterator_concept;
} && !requires { typename It::iterator_category; };
// An iterator that names no tag and makes its elements has the weakest
// category, but the concepts ask its operators. If it can go back, its elements
// can be read twice, so its operators are believed here, too. If it can't, they
// may be there only once, and it stays as weak as its category.
template <class It>
  requires says_nothing<It> && reads<It> &&
           (detail::find_ability<It>() > level::forward)
struct find_concept<It, void>
    : integral_constant<level, detail::find_ability<It>()> {};
#endif

/// What an iterator can do. `none` is for a type that isn't an iterator.
template <class It> inline constexpr level level_of = find_concept<It>::value;
template <class T>
inline constexpr level level_of<T *> =
    is_object_type<T> ? level::contiguous : level::none;

/// Keeps a template with this parameter out for all but iterators.
template <class It>
using if_reads = enable_if_t<(level_of<It> >= level::input), int>;
} // namespace detail

#if HEADSTART_CONCEPTS
/// The types that belong to an iterator, also if only C++20 knows it as one.
template <class It>
using iter_difference_t = typename conditional_t<
    detail::has_plain_traits<remove_cvref_t<It>>,
    incrementable_traits<remove_cvref_t<It>>,
    iterator_traits<remove_cvref_t<It>>>::difference_type;
template <class It>
using iter_value_t =
    typename conditional_t<detail::has_plain_traits<remove_cvref_t<It>>,
                           indirectly_readable_traits<remove_cvref_t<It>>,
                           iterator_traits<remove_cvref_t<It>>>::value_type;
#endif

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
