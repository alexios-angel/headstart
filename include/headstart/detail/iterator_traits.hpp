#ifndef HEADSTART_DETAIL_ITERATOR_TRAITS_HPP
#define HEADSTART_DETAIL_ITERATOR_TRAITS_HPP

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
#if HEADSTART_STANDARD >= 202002L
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
#if HEADSTART_STANDARD >= 202002L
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

#if HEADSTART_CONCEPTS
// Since C++20 an iterator needn't name all its types. They are then found out
// from what it can do.
template <class It>
concept steps = is_constructible_v<It, const It &> && requires(It i) {
  requires is_same_v<decltype(++i), It &>;
  *i;
  *i++;
};
template <class It>
concept reads = steps<It> && requires(const It &a) {
  typename It::value_type;
  static_cast<bool>(a == a);
  requires !is_same_v<decltype(*a), void>;
};
template <class It>
concept steps_twice =
    is_constructible_v<It> &&
    is_lvalue_reference_v<decltype(*declval<It &>())> && requires(It i) {
      requires is_same_v<remove_cvref_t<decltype(*i)>, typename It::value_type>;
      requires is_convertible_v<decltype(i++), const It &>;
      requires is_same_v<decltype(*i++), decltype(*i)>;
    };
template <class It>
concept steps_back = steps_twice<It> && requires(It i) {
  requires is_same_v<decltype(--i), It &>;
  requires is_convertible_v<decltype(i--), const It &>;
};
template <class It>
concept jumps = steps_back<It> && requires(It i, const It &a) {
  static_cast<bool>(a < a);
  i += a - a;
  i -= a - a;
  a + (a - a);
  a[a - a];
};
template <class It> struct difference_member {
  using type = void;
};
template <class It>
  requires requires { typename It::difference_type; }
struct difference_member<It> {
  using type = typename It::difference_type;
};
template <class It>
  requires(!requires { typename It::difference_type; }) &&
          requires(const It &a) { a - a; }
struct difference_member<It> {
  using type = decltype(declval<const It &>() - declval<const It &>());
};

template <class It> struct found_traits {};
template <class It>
  requires(steps<It> && !reads<It>)
struct found_traits<It> {
  using iterator_category = output_iterator_tag;
  using value_type = void;
  using difference_type = typename difference_member<It>::type;
  using pointer = void;
  using reference = void;
};
template <class It>
  requires reads<It>
struct found_traits<It> {
  using iterator_category = conditional_t<
      jumps<It>, random_access_iterator_tag,
      conditional_t<steps_back<It>, bidirectional_iterator_tag,
                    conditional_t<steps_twice<It>, forward_iterator_tag,
                                  input_iterator_tag>>>;
  using value_type = typename It::value_type;
  using difference_type = typename difference_member<It>::type;
  using pointer = typename pointer_member<It>::type;
  using reference = decltype(*declval<It &>());
};
#else
template <class It> struct found_traits {};
#endif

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
template <class T>
struct traits_of_pointer<
    T, enable_if_t<is_const_v<const T> &&
                   !is_same_v<const volatile T, const volatile void>>> {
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
template <class It> using iter_reference = decltype(*declval<It &>());

template <class Tag>
using level_from = decltype(detail::level_of_tag(static_cast<Tag *>(nullptr)));
template <class It, class = void>
struct find_level : integral_constant<level, level::none> {};
template <class It>
struct find_level<It, void_t<typename iterator_traits<It>::iterator_category>>
    : level_from<typename iterator_traits<It>::iterator_category> {};
template <class It, class = void> struct find_concept : find_level<It> {};
template <class It>
struct find_concept<It, void_t<typename It::iterator_concept>>
    : level_from<typename It::iterator_concept> {};

/// What an iterator can do. `none` is for a type that isn't an iterator.
template <class It> inline constexpr level level_of = find_concept<It>::value;
template <class T>
inline constexpr level level_of<T *> =
    is_const_v<const T> && !is_same_v<const volatile T, const volatile void>
        ? level::contiguous
        : level::none;

/// Keeps a template with this parameter out for all but iterators.
template <class It>
using if_reads = enable_if_t<(level_of<It> >= level::input), int>;
template <class It>
using if_forward = enable_if_t<(level_of<It> >= level::forward), int>;
} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
