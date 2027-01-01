#ifndef HEADSTART_DETAIL_RANGE_TO_HPP
#define HEADSTART_DETAIL_RANGE_TO_HPP

#include "all_view.hpp"
#include "array_types.hpp"
#include "from_range.hpp"
#include "range_adaptor.hpp"
#include "transform_view.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A container with the elements of a range: ranges::to<vector>().

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

template <class C, input_range R, class... Args>
  requires(!view<C>)
[[nodiscard]] constexpr C to(R &&range, Args &&...args);

namespace detail_to {
/// Whether the elements go into the container as they are. Otherwise they are
/// ranges, and have to become containers first.
template <class C, class R>
concept takes_elements =
    !input_range<C> || convertible_to<range_reference_t<R>, range_value_t<C>>;
/// Whether an algorithm of C++17 could go through a range.
template <class R>
concept is_old =
    common_range<R> && detail::level_of<iterator_t<R>> >= detail::level::input;

// How an element comes to the end of a container, from the best way on.
template <class C, class T>
concept emplaces_back = requires(C &container, T &&value) {
  container.emplace_back(static_cast<T &&>(value));
};
template <class C, class T>
concept pushes_back = requires(C &container, T &&value) {
  container.push_back(static_cast<T &&>(value));
};
template <class C, class T>
concept emplaces = requires(C &container, T &&value) {
  container.emplace(container.end(), static_cast<T &&>(value));
};
template <class C, class T>
concept appends = emplaces_back<C, T> || pushes_back<C, T> || emplaces<C, T> ||
                  requires(C &container, T &&value) {
                    container.insert(container.end(), static_cast<T &&>(value));
                  };
template <class C, class T> constexpr void append(C &container, T &&value) {
  if constexpr (emplaces_back<C, T>) {
    container.emplace_back(static_cast<T &&>(value));
  } else if constexpr (pushes_back<C, T>) {
    container.push_back(static_cast<T &&>(value));
  } else if constexpr (emplaces<C, T>) {
    container.emplace(container.end(), static_cast<T &&>(value));
  } else {
    container.insert(container.end(), static_cast<T &&>(value));
  }
}

template <class C>
concept reserves = sized_range<C> && requires(C &container, range_size_t<C> n) {
  container.reserve(n);
  { container.capacity() } -> same_as<range_size_t<C>>;
  { container.max_size() } -> same_as<range_size_t<C>>;
};
/// For a container without a constructor for ranges.
template <class C, class R> constexpr void fill(C &container, R &range) {
  if constexpr (sized_range<R> && reserves<C>) {
    container.reserve(static_cast<range_size_t<C>>(ranges::size(range)));
  }
  for (auto &&value : range) {
    detail_to::append(container, static_cast<decltype(value)>(value));
  }
}

/// Makes the containers inside of a container.
template <class C> struct makes_inner {
  template <class R> [[nodiscard]] constexpr C operator()(R &&range) const {
    if constexpr (is_bounded_array_v<remove_reference_t<R>>) {
      // `range` itself. In a constant, Visual Studio takes that name for the
      // whole table if it is the first row.
      return ranges::to<C>((&range)[0]);
    } else {
      return ranges::to<C>(static_cast<R &&>(range));
    }
  }
};

/// An iterator for old deduction guides. They only ask for its types.
template <class R> struct old_iterator {
  using iterator_category = detail::std_tag<detail::level::input>;
  using value_type = range_value_t<R>;
  using difference_type = ptrdiff_t;
  using pointer = remove_reference_t<range_reference_t<R>> *;
  using reference = range_reference_t<R>;
  reference operator*() const;
  pointer operator->() const;
  old_iterator &operator++();
  old_iterator operator++(int);
  bool operator==(const old_iterator &other) const;
};
/// The type that a template gets from a range.
template <template <class...> class C, class R, class... Args>
constexpr auto find_type() {
  if constexpr (requires { C(declval<R>(), declval<Args>()...); }) {
    return type_identity<decltype(C(declval<R>(), declval<Args>()...))>();
  } else if constexpr (requires {
                         C(from_range, declval<R>(), declval<Args>()...);
                       }) {
    return type_identity<decltype(C(from_range, declval<R>(),
                                    declval<Args>()...))>();
  } else {
    using it = old_iterator<R>;
    return type_identity<decltype(C(declval<it>(), declval<it>(),
                                    declval<Args>()...))>();
  }
}

/// Has everything but the range, and waits for that behind a pipe.
template <class F> struct waiting : range_adaptor_closure<waiting<F>> {
  F make;

  constexpr explicit waiting(F function) : make(static_cast<F &&>(function)) {}
  template <class R>
    requires requires(const F &f, R &&range) { f(static_cast<R &&>(range)); }
  [[nodiscard]] constexpr auto operator()(R &&range) const {
    return make(static_cast<R &&>(range));
  }
};
} // namespace detail_to

/// A container with the elements of a range. The other arguments go to its
/// constructor, too:
///
///     hs::ranges::to<hs::vector<int>>(numbers | hs::views::take(3))
///
/// If the container has other containers inside, those are made as well.
template <class C, input_range R, class... Args>
  requires(!view<C>)
[[nodiscard]] constexpr C to(R &&range, Args &&...args) {
  static_assert(__is_class(C) && same_as<C, remove_cv_t<C>>,
                "ranges::to makes a class that isn't const");
  if constexpr (!detail_to::takes_elements<C, R>) {
    static_assert(input_range<range_reference_t<R>>,
                  "the container has elements of another type than the range");
    using inner = detail_to::makes_inner<range_value_t<C>>;
    return ranges::to<C>(ref_view(range) | views::transform(inner()),
                         static_cast<Args &&>(args)...);
  } else if constexpr (constructible_from<C, R, Args...>) {
    return C(static_cast<R &&>(range), static_cast<Args &&>(args)...);
  } else if constexpr (constructible_from<C, from_range_t, R, Args...>) {
    return C(from_range, static_cast<R &&>(range),
             static_cast<Args &&>(args)...);
  } else if constexpr (detail_to::is_old<R> &&
                       constructible_from<C, iterator_t<R>, sentinel_t<R>,
                                          Args...>) {
    return C(ranges::begin(range), ranges::end(range),
             static_cast<Args &&>(args)...);
  } else {
    static_assert(constructible_from<C, Args...> &&
                      detail_to::appends<C, range_reference_t<R>>,
                  "a range can't become a container of this type");
    C container(static_cast<Args &&>(args)...);
    detail_to::fill(container, range);
    return container;
  }
}
/// The same for a template, which gets its arguments from the range:
///
///     hs::ranges::to<hs::vector>(numbers | hs::views::take(3))
template <template <class...> class C, input_range R, class... Args>
[[nodiscard]] constexpr auto to(R &&range, Args &&...args) {
  using type = typename decltype(detail_to::find_type<C, R, Args...>())::type;
  return ranges::to<type>(static_cast<R &&>(range),
                          static_cast<Args &&>(args)...);
}

/// The same behind a pipe:
///
///     numbers | hs::views::take(3) | hs::ranges::to<hs::vector>()
template <class C, class... Args>
  requires(!view<C>)
[[nodiscard]] constexpr auto to(Args &&...args) {
  return detail_to::waiting(
      [... kept = static_cast<Args &&>(args)]<class R>(R &&range) -> C
        requires input_range<R>
      { return ranges::to<C>(static_cast<R &&>(range), kept...); });
}
template <template <class...> class C, class... Args>
[[nodiscard]] constexpr auto to(Args &&...args) {
  return detail_to::waiting(
      [... kept = static_cast<Args &&>(args)]<class R>(R &&range)
        requires input_range<R>
      { return ranges::to<C>(static_cast<R &&>(range), kept...); });
}

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
