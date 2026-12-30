#ifndef HEADSTART_DETAIL_RANGE_ADAPTOR_HPP
#define HEADSTART_DETAIL_RANGE_ADAPTOR_HPP

#include "range_concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The pipe: `numbers | views::filter(even)` is views::filter(numbers, even).

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

/// The base class of a function object that takes a range. It lets the object
/// stand behind a pipe:
///
///     struct sum : hs::ranges::range_adaptor_closure<sum> {
///       constexpr int operator()(hs::ranges::input_range auto &&range) const;
///     };
///     numbers | hs::views::filter(even) | sum()
///
/// Two of them can be put together without a range, too.
template <class Derived>
  requires(__is_class(Derived)) && same_as<Derived, remove_cv_t<Derived>>
// NOLINTNEXTLINE(bugprone-crtp-constructor-accessibility): for aggregates.
struct range_adaptor_closure {};

namespace detail_pipe {
template <class T> T closure_of(const range_adaptor_closure<T> *);
/// What may stand behind a pipe.
template <class T>
concept closure = requires(remove_cvref_t<T> *it) {
  { detail_pipe::closure_of(it) } -> same_as<remove_cvref_t<T>>;
} && !range<remove_cvref_t<T>>;

/// Two of them, one after the other.
template <class First, class Second>
struct both : range_adaptor_closure<both<First, Second>> {
  HEADSTART_NO_UNIQUE_ADDRESS First first;
  HEADSTART_NO_UNIQUE_ADDRESS Second second;

  template <class R>
    requires requires(const First &f, const Second &s, R &&range) {
      s(f(static_cast<R &&>(range)));
    }
  [[nodiscard]] constexpr decltype(auto) operator()(R &&range) const & {
    return second(first(static_cast<R &&>(range)));
  }
  template <class R>
    requires requires(First &&f, Second &&s, R &&range) {
      static_cast<Second &&>(s)(
          static_cast<First &&>(f)(static_cast<R &&>(range)));
    }
  [[nodiscard]] constexpr decltype(auto) operator()(R &&range) && {
    return static_cast<Second &&>(second)(
        static_cast<First &&>(first)(static_cast<R &&>(range)));
  }
};

/// An adaptor that has its argument already and waits for the range, such as
/// views::take(3).
template <class Adaptor, class Argument>
struct waiting : range_adaptor_closure<waiting<Adaptor, Argument>> {
  HEADSTART_NO_UNIQUE_ADDRESS Argument argument;

  template <class R>
    requires requires(R &&range, const Argument &a) {
      Adaptor()(static_cast<R &&>(range), a);
    }
  [[nodiscard]] constexpr auto operator()(R &&range) const & {
    return Adaptor()(static_cast<R &&>(range), argument);
  }
  template <class R>
    requires requires(R &&range, Argument &&a) {
      Adaptor()(static_cast<R &&>(range), static_cast<Argument &&>(a));
    }
  [[nodiscard]] constexpr auto operator()(R &&range) && {
    return Adaptor()(static_cast<R &&>(range),
                     static_cast<Argument &&>(argument));
  }
};
/// The base class of an adaptor with an argument. It has the call that gets
/// only that.
// NOLINTNEXTLINE(bugprone-crtp-constructor-accessibility): for aggregates.
template <class Adaptor> struct takes_argument {
  template <class T>
    requires constructible_from<decay_t<T>, T>
  [[nodiscard]] constexpr auto operator()(T &&argument) const
      noexcept(is_nothrow_constructible_v<decay_t<T>, T>) {
    return waiting<Adaptor, decay_t<T>>{{}, static_cast<T &&>(argument)};
  }
};
} // namespace detail_pipe

template <range R, detail_pipe::closure C>
  requires requires(R &&range, C &&closure) {
    static_cast<C &&>(closure)(static_cast<R &&>(range));
  }
[[nodiscard]] constexpr decltype(auto) operator|(R &&range, C &&closure) {
  return static_cast<C &&>(closure)(static_cast<R &&>(range));
}
template <detail_pipe::closure C, detail_pipe::closure D>
  requires constructible_from<decay_t<C>, C> &&
           constructible_from<decay_t<D>, D>
[[nodiscard]] constexpr auto operator|(C &&first, D &&second) {
  return detail_pipe::both<decay_t<C>, decay_t<D>>{
      {},
      static_cast<C &&>(first),
      static_cast<D &&>(second),
  };
}

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
