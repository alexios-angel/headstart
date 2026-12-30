#ifndef HEADSTART_DETAIL_MADE_WITH_ALLOCATOR_HPP
#define HEADSTART_DETAIL_MADE_WITH_ALLOCATOR_HPP

#include "construct.hpp"
#include "pair.hpp"
#include "tuple.hpp"
#include "uses_allocator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Making an object with an allocator, whether its type wants one or not.

namespace headstart {
inline namespace HEADSTART_ABI {

template <class T, class Alloc, class... Args>
[[nodiscard]] constexpr T make_obj_using_allocator(const Alloc &alloc,
                                                   Args &&...args);

namespace detail {
/// Finds the arguments for the constructor of a T that take an allocator, too.
template <class T> struct args_for {
  template <class Alloc, class... Args>
  [[nodiscard]] static constexpr auto of(const Alloc &alloc,
                                         Args &&...args) noexcept {
    constexpr int place = allocator_place<T, Alloc, Args...>::value;
    if constexpr (place == 0) {
      static_assert(is_constructible_v<T, Args...>,
                    "nothing can be made of these arguments");
      return tuple<Args &&...>(static_cast<Args &&>(args)...);
    } else if constexpr (place == 1) {
      return tuple<allocator_arg_t, const Alloc &, Args &&...>(
          allocator_arg, alloc, static_cast<Args &&>(args)...);
    } else {
      static_assert(is_constructible_v<T, Args..., const Alloc &>,
                    "the type wants an allocator, but has no constructor that "
                    "takes one with these arguments");
      return tuple<Args &&..., const Alloc &>(static_cast<Args &&>(args)...,
                                              alloc);
    }
  }
};

/// Becomes a pair where one is made of it. It stands for something that isn't
/// a pair, but can be converted to one.
template <class Pair, class Alloc, class From> class pair_maker {
public:
  constexpr pair_maker(const Alloc &alloc, From &from) noexcept
      : alloc_(alloc), from_(from) {}
  [[nodiscard]] constexpr operator Pair() const {
    return make(static_cast<From &&>(from_));
  }

private:
  [[nodiscard]] constexpr Pair make(const Pair &pair) const {
    return headstart::make_obj_using_allocator<Pair>(alloc_, pair);
  }
  [[nodiscard]] constexpr Pair make(Pair &&pair) const {
    return headstart::make_obj_using_allocator<Pair>(
        alloc_, static_cast<Pair &&>(pair));
  }

  const Alloc &alloc_;
  From &from_;
};

/// A pair wants no allocator, but its parts may.
template <class T, class U> struct args_for<pair<T, U>> {
  template <class Alloc, class First, class Second>
  [[nodiscard]] static constexpr auto
  of(const Alloc &alloc, piecewise_construct_t /*tag*/, First &&first,
     Second &&second) noexcept {
    return headstart::make_tuple(
        piecewise_construct, part<T>(alloc, static_cast<First &&>(first)),
        part<U>(alloc, static_cast<Second &&>(second)));
  }
  template <class Alloc>
  [[nodiscard]] static constexpr auto of(const Alloc &alloc) noexcept {
    return of(alloc, piecewise_construct, tuple<>(), tuple<>());
  }
  template <class Alloc, class First, class Second>
  [[nodiscard]] static constexpr auto of(const Alloc &alloc, First &&first,
                                         Second &&second) noexcept {
    return of(alloc, piecewise_construct,
              tuple<First &&>(static_cast<First &&>(first)),
              tuple<Second &&>(static_cast<Second &&>(second)));
  }
  template <class Alloc, class Other>
  [[nodiscard]] static constexpr auto of(const Alloc &alloc,
                                         Other &&other) noexcept {
    if constexpr (is_pair_like<remove_cvref_t<Other>>) {
      return of(alloc, get<0>(static_cast<Other &&>(other)),
                get<1>(static_cast<Other &&>(other)));
    } else {
      using maker = pair_maker<pair<T, U>, Alloc, Other>;
      return tuple<maker>(maker(alloc, other));
    }
  }

private:
  template <class Part, class Alloc, class Args>
  static constexpr auto part(const Alloc &alloc, Args &&args) noexcept {
    return headstart::apply(
        [&](auto &&...each) {
          return args_for<remove_cv_t<Part>>::of(
              alloc, static_cast<decltype(each)>(each)...);
        },
        static_cast<Args &&>(args));
  }
};
} // namespace detail

/// The arguments for the constructor of a T, with an allocator among them if a
/// T wants one. For a pair they go to its parts.
template <class T, class Alloc, class... Args>
[[nodiscard]] constexpr auto
uses_allocator_construction_args(const Alloc &alloc, Args &&...args) noexcept {
  return detail::args_for<remove_cv_t<T>>::of(alloc,
                                              static_cast<Args &&>(args)...);
}
/// Makes a T, and gives it the allocator if it wants one.
template <class T, class Alloc, class... Args>
[[nodiscard]] constexpr T make_obj_using_allocator(const Alloc &alloc,
                                                   Args &&...args) {
  return headstart::make_from_tuple<T>(
      headstart::uses_allocator_construction_args<T>(
          alloc, static_cast<Args &&>(args)...));
}
/// The same in memory that is there already.
template <class T, class Alloc, class... Args>
constexpr T *uninitialized_construct_using_allocator(T *place,
                                                     const Alloc &alloc,
                                                     Args &&...args) {
  return headstart::apply(
      [&](auto &&...each) {
        return detail::make(place, static_cast<decltype(each)>(each)...);
      },
      headstart::uses_allocator_construction_args<T>(
          alloc, static_cast<Args &&>(args)...));
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
