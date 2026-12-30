#ifndef HEADSTART_ARRAY_HPP
#define HEADSTART_ARRAY_HPP

#include "detail/array_types.hpp"
#include "detail/equal.hpp"
#include "detail/fill.hpp"
#include "detail/initializer_list.hpp"
#include "detail/raise.hpp"
#include "detail/range_access.hpp"
#include "detail/relations.hpp"
#include "detail/stdexcept.hpp"
#include "detail/swap.hpp"
#include "detail/tuple_protocol.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <array>: a row of elements whose length is a part of its type.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// What an array has inside. Without elements it needs no T(), and there is
/// no place that it could give.
template <class T, size_t N> struct array_store {
  using type = T[N];
};
template <class T> struct array_store<T, 0> {
  struct type {
    constexpr operator T *() const noexcept { return nullptr; }
  };
};

} // namespace detail

/// N elements side by side, and nothing else.
///
///     constexpr hs::array primes = {2, 3, 5, 7};
///     static_assert(primes.size() == 4 && primes.back() == 7);
///
/// It has no constructors, so `hs::array<int, 4> a;` leaves the numbers
/// unknown, and `hs::array<int, 4> a = {1};` makes 1, 0, 0 and 0.
template <class T, size_t N> struct array {
  using value_type = T;
  using pointer = T *;
  using const_pointer = const T *;
  using reference = T &;
  using const_reference = const T &;
  using iterator = T *;
  using const_iterator = const T *;
  using reverse_iterator = headstart::reverse_iterator<iterator>;
  using const_reverse_iterator = headstart::reverse_iterator<const_iterator>;
  using size_type = size_t;
  using difference_type = ptrdiff_t;

  /// Use data() instead. This is public only because braces can't set what is
  /// private.
  typename detail::array_store<T, N>::type elements;

  [[nodiscard]] static constexpr size_t size() noexcept { return N; }
  [[nodiscard]] static constexpr size_t max_size() noexcept { return N; }
  [[nodiscard]] static constexpr bool empty() noexcept { return N == 0; }
  /// Where the first element is.
  [[nodiscard]] constexpr T *data() noexcept { return elements; }
  [[nodiscard]] constexpr const T *data() const noexcept { return elements; }

  [[nodiscard]] constexpr T &operator[](size_t index) noexcept {
    HEADSTART_EXPECT(index < N, "an array has no such element");
    return elements[index];
  }
  [[nodiscard]] constexpr const T &operator[](size_t index) const noexcept {
    HEADSTART_EXPECT(index < N, "an array has no such element");
    return elements[index];
  }
  /// The same, but throws out_of_range when it isn't there.
  [[nodiscard]] constexpr T &at(size_t index) {
    return elements[checked(index)];
  }
  [[nodiscard]] constexpr const T &at(size_t index) const {
    return elements[checked(index)];
  }
  [[nodiscard]] constexpr T &front() noexcept { return (*this)[0]; }
  [[nodiscard]] constexpr const T &front() const noexcept { return (*this)[0]; }
  [[nodiscard]] constexpr T &back() noexcept { return (*this)[N - 1]; }
  [[nodiscard]] constexpr const T &back() const noexcept {
    return (*this)[N - 1];
  }

  [[nodiscard]] constexpr T *begin() noexcept { return elements; }
  [[nodiscard]] constexpr const T *begin() const noexcept { return elements; }
  [[nodiscard]] constexpr const T *cbegin() const noexcept { return elements; }
  [[nodiscard]] constexpr T *end() noexcept { return elements + N; }
  [[nodiscard]] constexpr const T *end() const noexcept { return elements + N; }
  [[nodiscard]] constexpr const T *cend() const noexcept {
    return elements + N;
  }
  [[nodiscard]] constexpr reverse_iterator rbegin() noexcept {
    return reverse_iterator(end());
  }
  [[nodiscard]] constexpr const_reverse_iterator rbegin() const noexcept {
    return const_reverse_iterator(end());
  }
  [[nodiscard]] constexpr const_reverse_iterator crbegin() const noexcept {
    return rbegin();
  }
  [[nodiscard]] constexpr reverse_iterator rend() noexcept {
    return reverse_iterator(begin());
  }
  [[nodiscard]] constexpr const_reverse_iterator rend() const noexcept {
    return const_reverse_iterator(begin());
  }
  [[nodiscard]] constexpr const_reverse_iterator crend() const noexcept {
    return rend();
  }

  /// Gives all elements the same value.
  constexpr void fill(const T &value) { headstart::fill_n(data(), N, value); }
  /// Exchanges the elements one by one, as they are inside.
  constexpr void swap(array &other) noexcept(N == 0 ||
                                             is_nothrow_swappable_v<T>) {
    if constexpr (N != 0) {
      for (size_t i = 0; i < N; ++i) {
        detail::swap_values(elements[i], other.elements[i]);
      }
    }
  }

private:
  static constexpr size_t checked(size_t index) {
    if (index >= N) {
      detail::raise<out_of_range>("an array has no such element");
    }
    return index;
  }
};

/// `hs::array {1, 2, 3}` is an array<int, 3>.
template <class T, class... Rest>
array(T, Rest...)
    -> array<enable_if_t<(is_same_v<T, Rest> && ...), T>, 1 + sizeof...(Rest)>;

template <class T, size_t N>
[[nodiscard]] constexpr bool operator==(const array<T, N> &a,
                                        const array<T, N> &b) {
  return headstart::equal(a.begin(), a.end(), b.begin());
}
template <class T, size_t N>
[[nodiscard]] constexpr bool operator<(const array<T, N> &a,
                                       const array<T, N> &b) {
  return headstart::lexicographical_compare(a.begin(), a.end(), b.begin(),
                                            b.end());
}
HEADSTART_RELATIONS_OF((template <class T, size_t N>), (array<T, N>));
#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
template <class T, size_t N>
[[nodiscard]] constexpr auto operator<=>(const array<T, N> &a,
                                         const array<T, N> &b)
    -> detail::order_of<T, T> {
  return headstart::lexicographical_compare_three_way(
      a.begin(), a.end(), b.begin(), b.end(), detail::by_order());
}
#endif

template <class T, size_t N, enable_if_t<N == 0 || is_swappable_v<T>, int> = 0>
constexpr void swap(array<T, N> &a,
                    array<T, N> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

/// Element number `Index`, which the compiler checks.
template <size_t Index, class T, size_t N>
[[nodiscard]] constexpr T &get(array<T, N> &a) noexcept {
  static_assert(Index < N, "an array has no such element");
  return a.elements[Index];
}
template <size_t Index, class T, size_t N>
[[nodiscard]] constexpr const T &get(const array<T, N> &a) noexcept {
  static_assert(Index < N, "an array has no such element");
  return a.elements[Index];
}
template <size_t Index, class T, size_t N>
[[nodiscard]] constexpr T &&get(array<T, N> &&a) noexcept {
  return static_cast<T &&>(headstart::get<Index>(a));
}
template <size_t Index, class T, size_t N>
[[nodiscard]] constexpr const T &&get(const array<T, N> &&a) noexcept {
  return static_cast<const T &&>(headstart::get<Index>(a));
}

namespace detail {
/// Makes an array of the elements of another row, as From is moved or copied.
template <class From, class T, size_t N, size_t... I>
constexpr array<remove_cv_t<T>, N>
elements_of(T (&row)[N], index_sequence<I...> /*numbers*/) {
  return {{static_cast<From>(row[I])...}};
}
template <class From, class T, size_t N>
constexpr array<remove_cv_t<T>, N> make_array(T (&row)[N]) {
  static_assert(!is_array_v<T>, "to_array() can't copy a row of rows");
  static_assert(is_constructible_v<remove_cv_t<T>, From>,
                "to_array() needs elements that it can copy, or move out of a "
                "row that nobody needs any more");
  if constexpr (__is_trivially_copyable(T) && !is_volatile_v<T> &&
                __is_trivially_constructible(remove_cv_t<T>)) {
    // A list of a thousand numbers would cost the compiler a second.
    array<remove_cv_t<T>, N> made{};
    for (size_t i = 0; i < N; ++i) {
      made.elements[i] = static_cast<From>(row[i]);
    }
    return made;
  } else {
    return detail::elements_of<From>(row, make_index_sequence<N>());
  }
}
} // namespace detail

/// Makes an array of a row in braces, a text or any other built-in array.
template <class T, size_t N>
[[nodiscard]] constexpr array<remove_cv_t<T>, N> to_array(T (&row)[N]) noexcept(
    is_nothrow_constructible_v<remove_cv_t<T>, T &>) {
  return detail::make_array<T &>(row);
}
template <class T, size_t N>
[[nodiscard]] constexpr array<remove_cv_t<T>, N>
to_array(T (&&row)[N]) noexcept(is_nothrow_constructible_v<remove_cv_t<T>, T>) {
  return detail::make_array<T &&>(row);
}

} // namespace HEADSTART_ABI
} // namespace headstart

HEADSTART_TUPLE_SIZE(N, (headstart::array<T, N>), class T,
                     decltype(sizeof(0)) N);
HEADSTART_BEGIN_STD
template <decltype(sizeof(0)) Index, class T, decltype(sizeof(0)) N>
struct tuple_element<Index, headstart::array<T, N>> {
  static_assert(Index < N, "an array has no such element");
  using type = T;
};
template <decltype(sizeof(0)) Index, class T, decltype(sizeof(0)) N>
struct tuple_element<Index, const headstart::array<T, N>> {
  static_assert(Index < N, "an array has no such element");
  using type = const T;
};
HEADSTART_END_STD

#endif
