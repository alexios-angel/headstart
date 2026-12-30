#ifndef HEADSTART_FUNCTIONAL_HPP
#define HEADSTART_FUNCTIONAL_HPP

#include "detail/function.hpp"
#include "detail/hash.hpp"
#include "detail/operations.hpp"
#include "detail/range_operations.hpp"
#include "detail/reference_wrapper.hpp"
#include "detail/searchers.hpp"
#include "detail/tuple.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Functions as values: keep them, bind arguments to them, pass operators.
namespace headstart {
inline namespace HEADSTART_ABI {

/// Calls anything that can be called. For a pointer to a member the first
/// argument is the object.
template <class F, class... Args>
constexpr invoke_result_t<F, Args...>
invoke(F &&function,
       Args &&...args) noexcept(is_nothrow_invocable_v<F, Args...>) {
  return detail::invoke(static_cast<F &&>(function),
                        static_cast<Args &&>(args)...);
}
/// The same, and the result becomes an R.
template <class R, class F, class... Args,
          enable_if_t<is_invocable_r_v<R, F, Args...>, int> = 0>
constexpr R
invoke_r(F &&function,
         Args &&...args) noexcept(is_nothrow_invocable_r_v<R, F, Args...>) {
  return detail::invoke_as<R>(static_cast<F &&>(function),
                              static_cast<Args &&>(args)...);
}

namespace detail {
template <class Object> struct member_caller {
  Object member;
  template <class... Args>
  constexpr auto operator()(Args &&...args) const
      noexcept(is_nothrow_invocable_v<const Object &, Args...>)
          -> invoke_result_t<const Object &, Args...> {
    return detail::invoke(member, static_cast<Args &&>(args)...);
  }
};
} // namespace detail
/// A pointer to a member as a function that takes the object first.
template <class T, class Class>
[[nodiscard]] constexpr detail::member_caller<T Class::*>
mem_fn(T Class::*member) noexcept {
  return {member};
}

namespace detail {
/// Something to call and what is bound to it. Way says how both and the
/// arguments go together. What is const or a temporary stays so in the call.
template <class Way, class... Bound> class call_wrapper {
public:
  template <class... T>
  constexpr explicit call_wrapper(from_values, T &&...values)
      : bound_(static_cast<T &&>(values)...) {}

#define HEADSTART_CALL_BOUND(...)                                              \
  template <class... Args,                                                     \
            class Fit = invoke_traits<void, Way, tuple<Bound...> __VA_ARGS__,  \
                                      Args...>,                                \
            enable_if_t<Fit::can, int> = 0>                                    \
  constexpr typename Fit::type operator()(Args &&...args)                      \
      __VA_ARGS__ noexcept(Fit::nothrow) {                                     \
    return Way()(static_cast<tuple<Bound...> __VA_ARGS__>(bound_),             \
                 static_cast<Args &&>(args)...);                               \
  }                                                                            \
  template <class... Args,                                                     \
            enable_if_t<!invoke_traits<void, Way, tuple<Bound...> __VA_ARGS__, \
                                       Args...>::can,                          \
                        int> = 0>                                              \
  void operator()(Args &&...) __VA_ARGS__ = delete
  HEADSTART_CALL_BOUND(&);
  HEADSTART_CALL_BOUND(const &);
  HEADSTART_CALL_BOUND(&&);
  HEADSTART_CALL_BOUND(const &&);

private:
  tuple<Bound...> bound_;
};

struct call_not {
  template <class Bound, class... Args>
  constexpr auto operator()(Bound &&bound, Args &&...args) const
      noexcept(noexcept(!detail::invoke(get<0>(static_cast<Bound &&>(bound)),
                                        static_cast<Args &&>(args)...)))
          -> decltype(!detail::invoke(get<0>(static_cast<Bound &&>(bound)),
                                      static_cast<Args &&>(args)...)) {
    return !detail::invoke(get<0>(static_cast<Bound &&>(bound)),
                           static_cast<Args &&>(args)...);
  }
};
template <class Indices> struct call_front;
template <size_t... I> struct call_front<index_sequence<I...>> {
  template <class Bound, class... Args>
  constexpr auto operator()(Bound &&bound, Args &&...args) const noexcept(
      noexcept(detail::invoke(get<0>(static_cast<Bound &&>(bound)),
                              get<I + 1>(static_cast<Bound &&>(bound))...,
                              static_cast<Args &&>(args)...)))
      -> decltype(detail::invoke(get<0>(static_cast<Bound &&>(bound)),
                                 get<I + 1>(static_cast<Bound &&>(bound))...,
                                 static_cast<Args &&>(args)...)) {
    return detail::invoke(get<0>(static_cast<Bound &&>(bound)),
                          get<I + 1>(static_cast<Bound &&>(bound))...,
                          static_cast<Args &&>(args)...);
  }
};
template <class Indices> struct call_back;
template <size_t... I> struct call_back<index_sequence<I...>> {
  template <class Bound, class... Args>
  constexpr auto operator()(Bound &&bound, Args &&...args) const noexcept(
      noexcept(detail::invoke(get<0>(static_cast<Bound &&>(bound)),
                              static_cast<Args &&>(args)...,
                              get<I + 1>(static_cast<Bound &&>(bound))...)))
      -> decltype(detail::invoke(get<0>(static_cast<Bound &&>(bound)),
                                 static_cast<Args &&>(args)...,
                                 get<I + 1>(static_cast<Bound &&>(bound))...)) {
    return detail::invoke(get<0>(static_cast<Bound &&>(bound)),
                          static_cast<Args &&>(args)...,
                          get<I + 1>(static_cast<Bound &&>(bound))...);
  }
};

/// A function that is known while compiling, as an object without data.
template <auto Function> struct constant_function {
  template <class... Args>
  constexpr auto operator()(Args &&...args) const
      noexcept(is_nothrow_invocable_v<decltype((Function)), Args...>)
          -> invoke_result_t<decltype((Function)), Args...> {
    return detail::invoke(Function, static_cast<Args &&>(args)...);
  }
};
} // namespace detail

/// Calls the function and turns the answer round.
template <class F> [[nodiscard]] constexpr auto not_fn(F &&function) {
  return detail::call_wrapper<detail::call_not, decay_t<F>>(
      detail::from_values{}, static_cast<F &&>(function));
}
template <auto Function> [[nodiscard]] constexpr auto not_fn() noexcept {
  return headstart::not_fn(detail::constant_function<Function>());
}
/// A function that has its first arguments already.
template <class F, class... Args,
          enable_if_t<__is_constructible(decay_t<F>, F) &&
                          (__is_constructible(decay_t<Args>, Args) && ...),
                      int> = 0>
[[nodiscard]] constexpr auto bind_front(F &&function, Args &&...args) {
  return detail::call_wrapper<detail::call_front<index_sequence_for<Args...>>,
                              decay_t<F>, decay_t<Args>...>(
      detail::from_values{}, static_cast<F &&>(function),
      static_cast<Args &&>(args)...);
}
/// The same for a function that is known while compiling. It takes no room.
template <auto Function, class... Args>
[[nodiscard]] constexpr auto bind_front(Args &&...args) {
  return headstart::bind_front(detail::constant_function<Function>(),
                               static_cast<Args &&>(args)...);
}
/// A function that has its last arguments already.
template <class F, class... Args,
          enable_if_t<__is_constructible(decay_t<F>, F) &&
                          (__is_constructible(decay_t<Args>, Args) && ...),
                      int> = 0>
[[nodiscard]] constexpr auto bind_back(F &&function, Args &&...args) {
  return detail::call_wrapper<detail::call_back<index_sequence_for<Args...>>,
                              decay_t<F>, decay_t<Args>...>(
      detail::from_values{}, static_cast<F &&>(function),
      static_cast<Args &&>(args)...);
}
template <auto Function, class... Args>
[[nodiscard]] constexpr auto bind_back(Args &&...args) {
  return headstart::bind_back(detail::constant_function<Function>(),
                              static_cast<Args &&>(args)...);
}

namespace detail {
template <int> struct placeholder {};
/// Stands for a result that nobody asked for by name.
struct own_result {};
template <class Result, class F, class... Bound> class binder;
} // namespace detail
/// The place of an argument in a call of what bind gave: _1 is the first one.
namespace placeholders {
inline constexpr detail::placeholder<1> _1{};
inline constexpr detail::placeholder<2> _2{};
inline constexpr detail::placeholder<3> _3{};
inline constexpr detail::placeholder<4> _4{};
inline constexpr detail::placeholder<5> _5{};
inline constexpr detail::placeholder<6> _6{};
inline constexpr detail::placeholder<7> _7{};
inline constexpr detail::placeholder<8> _8{};
inline constexpr detail::placeholder<9> _9{};
inline constexpr detail::placeholder<10> _10{};
} // namespace placeholders

/// The number of a placeholder, and 0 for other types.
template <class T> struct is_placeholder : integral_constant<int, 0> {};
template <class T> struct is_placeholder<const T> : is_placeholder<T> {};
template <class T> struct is_placeholder<volatile T> : is_placeholder<T> {};
template <class T>
struct is_placeholder<const volatile T> : is_placeholder<T> {};
template <int N>
struct is_placeholder<detail::placeholder<N>> : integral_constant<int, N> {};
template <class T>
inline constexpr int is_placeholder_v = is_placeholder<T>::value;

/// Whether bind has made a type. Then it is called inside another bind.
template <class T> struct is_bind_expression : false_type {};
template <class T>
struct is_bind_expression<const T> : is_bind_expression<T> {};
template <class T>
struct is_bind_expression<volatile T> : is_bind_expression<T> {};
template <class T>
struct is_bind_expression<const volatile T> : is_bind_expression<T> {};
template <class... T>
struct is_bind_expression<detail::binder<T...>> : true_type {};
template <class T>
inline constexpr bool is_bind_expression_v = is_bind_expression<T>::value;

namespace detail {
template <class T> inline constexpr bool is_reference_object = false;
template <class T>
inline constexpr bool is_reference_object<reference_wrapper<T>> = true;

/// What a bound argument stands for in a call with these arguments: itself (0),
/// what a reference_wrapper refers to (1), the result of another bind (2) or
/// one of the arguments (3).
template <class T>
inline constexpr int bound_kind = is_reference_object<T>     ? 1
                                  : is_bind_expression_v<T>  ? 2
                                  : is_placeholder_v<T> != 0 ? 3
                                                             : 0;
template <int> struct bound_argument {
  template <class T, class Args>
  static constexpr T &get_from(T &bound, Args &) noexcept {
    return bound;
  }
};
template <> struct bound_argument<1> {
  template <class T, class Args>
  static constexpr auto &get_from(T &bound, Args &) noexcept {
    return bound.get();
  }
};
template <> struct bound_argument<2> {
  template <class T, class... Args, size_t... I>
  static constexpr auto call(T &bound, tuple<Args...> &args,
                             index_sequence<I...>)
      -> decltype(bound(static_cast<Args &&>(get<I>(args))...)) {
    return bound(static_cast<Args &&>(get<I>(args))...);
  }
  template <class T, class... Args>
  static constexpr auto get_from(T &bound, tuple<Args...> &args)
      -> decltype(call(bound, args, index_sequence_for<Args...>())) {
    return call(bound, args, index_sequence_for<Args...>());
  }
};
template <> struct bound_argument<3> {
  template <class T, class... Args,
            size_t I = static_cast<size_t>(is_placeholder_v<T>) - 1,
            enable_if_t<(I < sizeof...(Args)), int> = 0>
  static constexpr auto get_from(T &, tuple<Args...> &args) noexcept
      -> nth_type_t<I, Args...> && {
    return static_cast<nth_type_t<I, Args...> &&>(get<I>(args));
  }
};
template <class T, class Args>
constexpr auto bound_value(T &bound, Args &args)
    -> decltype(bound_argument<bound_kind<remove_cv_t<T>>>::get_from(bound,
                                                                     args)) {
  return bound_argument<bound_kind<remove_cv_t<T>>>::get_from(bound, args);
}

template <class Result, class F, class Bound, class Args, size_t... I>
constexpr auto call_bound(F &function, Bound &bound, Args args,
                          index_sequence<I...>)
    -> conditional_t<is_same_v<Result, own_result>,
                     decltype(detail::invoke(function,
                                             detail::bound_value(get<I>(bound),
                                                                 args)...)),
                     Result> {
  return detail::invoke_as<
      conditional_t<is_same_v<Result, own_result>,
                    decltype(detail::invoke(
                        function, detail::bound_value(get<I>(bound), args)...)),
                    Result>>(function,
                             detail::bound_value(get<I>(bound), args)...);
}

template <class Result, class F, class... Bound> class binder {
public:
  template <class G, class... T>
  constexpr explicit binder(from_values, G &&f, T &&...values)
      : function_(static_cast<G &&>(f)), bound_(static_cast<T &&>(values)...) {}

  template <class... Args>
  constexpr auto operator()(Args &&...args)
      -> decltype(detail::call_bound<Result>(
          declval<F &>(), declval<tuple<Bound...> &>(),
          tuple<Args &&...>(static_cast<Args &&>(args)...),
          index_sequence_for<Bound...>())) {
    return detail::call_bound<Result>(
        function_, bound_, tuple<Args &&...>(static_cast<Args &&>(args)...),
        index_sequence_for<Bound...>());
  }
  template <class... Args>
  constexpr auto operator()(Args &&...args) const
      -> decltype(detail::call_bound<Result>(
          declval<const F &>(), declval<const tuple<Bound...> &>(),
          tuple<Args &&...>(static_cast<Args &&>(args)...),
          index_sequence_for<Bound...>())) {
    return detail::call_bound<Result>(
        function_, bound_, tuple<Args &&...>(static_cast<Args &&>(args)...),
        index_sequence_for<Bound...>());
  }

private:
  F function_;
  tuple<Bound...> bound_;
};
} // namespace detail

/// A function with some arguments fixed and others in a new order, as in
/// `bind(f, _2, 5, _1)`. A lambda is easier to read and to compile.
template <class F, class... Args, enable_if_t<!is_same_v<F, void>, int> = 0>
[[nodiscard]] constexpr detail::binder<detail::own_result, decay_t<F>,
                                       decay_t<Args>...>
bind(F &&function, Args &&...args) {
  return detail::binder<detail::own_result, decay_t<F>, decay_t<Args>...>(
      detail::from_values{}, static_cast<F &&>(function),
      static_cast<Args &&>(args)...);
}
template <class Result, class F, class... Args>
[[nodiscard]] constexpr detail::binder<Result, decay_t<F>, decay_t<Args>...>
bind(F &&function, Args &&...args) {
  return detail::binder<Result, decay_t<F>, decay_t<Args>...>(
      detail::from_values{}, static_cast<F &&>(function),
      static_cast<Args &&>(args)...);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
