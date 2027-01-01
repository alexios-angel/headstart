#ifndef HEADSTART_VARIANT_HPP
#define HEADSTART_VARIANT_HPP

#include "detail/hash.hpp"
#include "detail/invoke.hpp"
#include "detail/raise.hpp"
#include "detail/relations.hpp"
#include "detail/variant_storage.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A value of one of several types.

namespace headstart {
inline namespace HEADSTART_ABI {

/// What get() and visit() throw when the variant has another value or none.
class HEADSTART_ONE_PER_PROGRAM bad_variant_access : public exception {
public:
  constexpr bad_variant_access() noexcept = default;
  constexpr bad_variant_access(const bad_variant_access &) noexcept = default;
  bad_variant_access &operator=(const bad_variant_access &) noexcept = default;
  // GCC before version 13 finds it in a constant only if it has a body.
  // NOLINTNEXTLINE(modernize-use-equals-default)
  HEADSTART_CONSTEXPR20 ~bad_variant_access() override {}
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *
  what() const noexcept override {
    return "headstart::bad_variant_access";
  }
};

/// The type of nothing. As the first type of a variant it lets the variant
/// begin without a value.
struct monostate {};
// NOLINTBEGIN(bugprone-macro-parentheses): the sign is an operator.
#define HEADSTART_MONOSTATE_RELATION(sign)                                     \
  [[nodiscard]] constexpr bool operator sign(monostate, monostate) noexcept {  \
    return 0 sign 0;                                                           \
  }
HEADSTART_MONOSTATE_RELATION(==)
HEADSTART_MONOSTATE_RELATION(!=)
HEADSTART_MONOSTATE_RELATION(<)
HEADSTART_MONOSTATE_RELATION(>)
HEADSTART_MONOSTATE_RELATION(<=)
HEADSTART_MONOSTATE_RELATION(>=)
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
template <class None = int>
[[nodiscard]] constexpr auto operator<=>(monostate, monostate) noexcept
    -> detail::known<std::strong_ordering, None> {
  return detail::later<std::strong_ordering, None>::type::equal;
}
#endif

template <class... T> class variant;

/// How many types a variant has.
template <class T> struct variant_size;
template <class... T>
struct variant_size<variant<T...>> : integral_constant<size_t, sizeof...(T)> {};
template <class T> struct variant_size<const T> : variant_size<T> {};
template <class T> struct variant_size<volatile T> : variant_size<T> {};
template <class T> struct variant_size<const volatile T> : variant_size<T> {};
template <class T>
inline constexpr size_t variant_size_v = variant_size<T>::value;

/// Type number Index of a variant.
template <size_t Index, class T> struct variant_alternative;
template <size_t Index, class T>
using variant_alternative_t = typename variant_alternative<Index, T>::type;
template <size_t Index, class... T>
struct variant_alternative<Index, variant<T...>> {
  static_assert(Index < sizeof...(T), "this variant has fewer types");
  using type = detail::nth_type_t<Index, T...>;
};
template <size_t Index, class T> struct variant_alternative<Index, const T> {
  using type = const variant_alternative_t<Index, T>;
};
template <size_t Index, class T> struct variant_alternative<Index, volatile T> {
  using type = volatile variant_alternative_t<Index, T>;
};
template <size_t Index, class T>
struct variant_alternative<Index, const volatile T> {
  using type = const volatile variant_alternative_t<Index, T>;
};

/// The index of a variant without a value.
inline constexpr size_t variant_npos = static_cast<size_t>(-1);

namespace detail {
/// Whether a variant can have a T.
template <class T>
inline constexpr bool can_be_choice =
    !is_reference_v<T> && is_destructible_v<T>;
template <class T> inline constexpr bool can_be_choice<T[]> = false;
template <class T, size_t N> inline constexpr bool can_be_choice<T[N]> = false;

/// Reaches the value of a variant without a question.
struct variant_access {
  template <size_t Index, class Variant>
  static constexpr auto &look_up(Variant &v) noexcept {
    return detail::look_up<Index>(v.room);
  }
};
/// The same, as a value that may be moved if the variant may.
template <size_t Index, class Variant>
constexpr decltype(auto) choice_of(Variant &&v) noexcept {
  auto &value = variant_access::look_up<Index>(v);
  if constexpr (is_lvalue_reference_v<Variant>) {
    return (value);
  } else {
    return static_cast<remove_reference_t<decltype(value)> &&>(value);
  }
}
} // namespace detail

/// A value of one of these types. index() says which one it is, get<int>(v)
/// gives it, and visit(f, v) calls f with it.
template <class... T>
class variant : private detail::special_members<detail::variant_storage<T...>,
                                                detail::members_of<T...>> {
  static_assert(sizeof...(T) > 0, "a variant needs at least one type");
  static_assert((detail::can_be_choice<T> && ...),
                "a variant can't have references, arrays or void");
  using base = detail::special_members<detail::variant_storage<T...>,
                                       detail::members_of<T...>>;
  template <size_t Index> using type_at = detail::nth_type_t<Index, T...>;
  /// Which of the types a value becomes. It has a name here, because Visual
  /// Studio loses a constructor with this pack in its conditions on the way to
  /// a class that inherits it.
  template <class From> using chosen = detail::chosen_type<From, T...>;
  friend struct detail::variant_access;

public:
  template <class First = type_at<0>,
            enable_if_t<is_constructible_v<First>, int> = 0>
  constexpr variant() noexcept(is_nothrow_constructible_v<First>)
      : base(in_place_index<0>) {}
  variant(const variant &) = default;
  variant(variant &&) = default;

  template <
      class From, class Plain = remove_cvref_t<From>,
      enable_if_t<!is_same_v<Plain, variant> && !detail::is_in_place<Plain>,
                  int> = 0,
      size_t Index = chosen<From>::value,
      enable_if_t<is_constructible_v<type_at<Index>, From>, int> = 0>
  constexpr variant(From &&from) noexcept(
      is_nothrow_constructible_v<type_at<Index>, From>)
      : base(in_place_index<Index>, static_cast<From &&>(from)) {}

  template <class U, class... Args,
            enable_if_t<detail::count_type<U, T...> == 1 &&
                            is_constructible_v<U, Args...>,
                        int> = 0>
  constexpr explicit variant(in_place_type_t<U>, Args &&...args)
      : base(in_place_index<detail::find_type<U, T...>()>,
             static_cast<Args &&>(args)...) {}
  template <class U, class V, class... Args,
            enable_if_t<
                detail::count_type<U, T...> == 1 &&
                    is_constructible_v<U, std::initializer_list<V> &, Args...>,
                int> = 0>
  constexpr explicit variant(in_place_type_t<U>, std::initializer_list<V> list,
                             Args &&...args)
      : base(in_place_index<detail::find_type<U, T...>()>, list,
             static_cast<Args &&>(args)...) {}
  template <size_t Index, class... Args,
            enable_if_t<(Index < sizeof...(T)), int> = 0,
            enable_if_t<is_constructible_v<type_at<Index>, Args...>, int> = 0>
  constexpr explicit variant(in_place_index_t<Index> at, Args &&...args)
      : base(at, static_cast<Args &&>(args)...) {}
  template <size_t Index, class V, class... Args,
            enable_if_t<(Index < sizeof...(T)), int> = 0,
            enable_if_t<is_constructible_v<type_at<Index>,
                                           std::initializer_list<V> &, Args...>,
                        int> = 0>
  constexpr explicit variant(in_place_index_t<Index> at,
                             std::initializer_list<V> list, Args &&...args)
      : base(at, list, static_cast<Args &&>(args)...) {}

  variant &operator=(const variant &) = default;
  variant &operator=(variant &&) = default;
  template <class From,
            enable_if_t<!is_same_v<remove_cvref_t<From>, variant>, int> = 0,
            size_t Index = chosen<From>::value,
            bool Yes = is_constructible_v<type_at<Index>, From> &&
                       __is_assignable(type_at<Index> &, From),
            enable_if_t<Yes, int> = 0>
  constexpr variant &operator=(From &&from) noexcept(
      is_nothrow_constructible_v<type_at<Index>, From> &&
      detail::assigns_quietly<type_at<Index> &, From>) {
    this->template assign<Index>(static_cast<From &&>(from));
    return *this;
  }

  /// Ends the old value and makes a new one of these arguments. If that fails,
  /// the variant has no value.
  template <class U, class... Args,
            enable_if_t<detail::count_type<U, T...> == 1 &&
                            is_constructible_v<U, Args...>,
                        int> = 0>
  constexpr U &emplace(Args &&...args) {
    return this->template replace<detail::find_type<U, T...>()>(
        static_cast<Args &&>(args)...);
  }
  template <class U, class V, class... Args,
            enable_if_t<
                detail::count_type<U, T...> == 1 &&
                    is_constructible_v<U, std::initializer_list<V> &, Args...>,
                int> = 0>
  constexpr U &emplace(std::initializer_list<V> list, Args &&...args) {
    return this->template replace<detail::find_type<U, T...>()>(
        list, static_cast<Args &&>(args)...);
  }
  template <size_t Index, class... Args,
            enable_if_t<is_constructible_v<type_at<Index>, Args...>, int> = 0>
  constexpr type_at<Index> &emplace(Args &&...args) {
    return this->template replace<Index>(static_cast<Args &&>(args)...);
  }
  template <size_t Index, class V, class... Args,
            enable_if_t<is_constructible_v<type_at<Index>,
                                           std::initializer_list<V> &, Args...>,
                        int> = 0>
  constexpr type_at<Index> &emplace(std::initializer_list<V> list,
                                    Args &&...args) {
    return this->template replace<Index>(list, static_cast<Args &&>(args)...);
  }

  /// Whether there is no value, because making one has failed.
  [[nodiscard]] constexpr bool valueless_by_exception() const noexcept {
    return this->which == base::none;
  }
  /// The number of the type of the value.
  [[nodiscard]] constexpr size_t index() const noexcept {
    // In the type of `which`, the next number after `none` is 0.
    return static_cast<size_t>(
               static_cast<decltype(this->which)>(this->which + 1)) -
           1;
  }

  constexpr void swap(variant &other) noexcept((
      (is_nothrow_constructible_v<T, T> && is_nothrow_swappable_v<T>) && ...)) {
    if (this->which != other.which) {
      this->exchange(other);
    } else if (!valueless_by_exception()) {
      detail::at_index<void, sizeof...(T)>(this->which, [&](auto at) {
        constexpr size_t index = decltype(at)::value;
        detail::swap_values(detail::look_up<index>(this->room),
                            detail::look_up<index>(other.room));
      });
    }
  }

#if defined(__cpp_explicit_this_parameter)
  /// The same as the function visit().
  template <int = 0, class Self, class F>
  constexpr decltype(auto) visit(this Self &&self, F &&f);
  template <class R, class Self, class F>
  constexpr R visit(this Self &&self, F &&f);
#endif
};

template <class... T>
constexpr auto swap(variant<T...> &a,
                    variant<T...> &b) noexcept(noexcept(a.swap(b)))
    -> enable_if_t<((is_constructible_v<T, T> && is_swappable_v<T>) && ...)> {
  a.swap(b);
}

/// Whether the value is of this type, which the variant has only once.
template <class U, class... T>
[[nodiscard]] constexpr bool
holds_alternative(const variant<T...> &v) noexcept {
  return v.index() == detail::find_type<U, T...>();
}

/// A pointer to the value if it is of this type, or nullptr.
template <size_t Index, class... T>
[[nodiscard]] constexpr variant_alternative_t<Index, variant<T...>> *
get_if(variant<T...> *v) noexcept {
  return v != nullptr && v->index() == Index
             ? __builtin_addressof(detail::choice_of<Index>(*v))
             : nullptr;
}
template <size_t Index, class... T>
[[nodiscard]] constexpr const variant_alternative_t<Index, variant<T...>> *
get_if(const variant<T...> *v) noexcept {
  return v != nullptr && v->index() == Index
             ? __builtin_addressof(detail::choice_of<Index>(*v))
             : nullptr;
}
template <class U, class... T>
[[nodiscard]] constexpr U *get_if(variant<T...> *v) noexcept {
  return headstart::get_if<detail::find_type<U, T...>()>(v);
}
template <class U, class... T>
[[nodiscard]] constexpr const U *get_if(const variant<T...> *v) noexcept {
  return headstart::get_if<detail::find_type<U, T...>()>(v);
}

namespace detail {
template <size_t Index, class Variant>
constexpr decltype(auto) get_choice(Variant &&v) {
  static_assert(Index < variant_size_v<remove_reference_t<Variant>>,
                "this variant has fewer types");
  if (v.index() != Index) {
    detail::raise<bad_variant_access>();
  }
  return detail::choice_of<Index>(static_cast<Variant &&>(v));
}
} // namespace detail

/// The value, which has to be of this type. The type can be named or counted.
template <size_t Index, class... T>
[[nodiscard]] constexpr variant_alternative_t<Index, variant<T...>> &
get(variant<T...> &v) {
  return detail::get_choice<Index>(v);
}
template <size_t Index, class... T>
[[nodiscard]] constexpr const variant_alternative_t<Index, variant<T...>> &
get(const variant<T...> &v) {
  return detail::get_choice<Index>(v);
}
template <size_t Index, class... T>
[[nodiscard]] constexpr variant_alternative_t<Index, variant<T...>> &&
get(variant<T...> &&v) {
  return detail::get_choice<Index>(static_cast<variant<T...> &&>(v));
}
template <size_t Index, class... T>
[[nodiscard]] constexpr const variant_alternative_t<Index, variant<T...>> &&
get(const variant<T...> &&v) {
  return detail::get_choice<Index>(static_cast<const variant<T...> &&>(v));
}
template <class U, class... T>
[[nodiscard]] constexpr U &get(variant<T...> &v) {
  return detail::get_choice<detail::find_type<U, T...>()>(v);
}
template <class U, class... T>
[[nodiscard]] constexpr const U &get(const variant<T...> &v) {
  return detail::get_choice<detail::find_type<U, T...>()>(v);
}
template <class U, class... T>
[[nodiscard]] constexpr U &&get(variant<T...> &&v) {
  return detail::get_choice<detail::find_type<U, T...>()>(
      static_cast<variant<T...> &&>(v));
}
template <class U, class... T>
[[nodiscard]] constexpr const U &&get(const variant<T...> &&v) {
  return detail::get_choice<detail::find_type<U, T...>()>(
      static_cast<const variant<T...> &&>(v));
}

// A variant with a smaller index is less, and one without a value is less than
// all others. Two values of the same type compare as they do by themselves.
// The values have names, because Visual Studio can't copy an empty one in a
// constant right out of the function that finds it.
#define HEADSTART_VARIANT_RELATION(sign)                                       \
  template <class... T>                                                        \
  [[nodiscard]] constexpr auto operator sign(const variant<T...> &a,           \
                                             const variant<T...> &b)           \
      ->decltype((                                                             \
          static_cast<bool>(declval<const T &>() sign declval<const T &>()) && \
          ...)) {                                                              \
    if (a.index() != b.index() || a.valueless_by_exception()) {                \
      return a.index() + 1 sign b.index() + 1;                                 \
    }                                                                          \
    return detail::at_index<bool, sizeof...(T)>(a.index(), [&](auto at) {      \
      constexpr size_t index = decltype(at)::value;                            \
      const auto &value_a = detail::choice_of<index>(a);                       \
      const auto &value_b = detail::choice_of<index>(b);                       \
      return static_cast<bool>(value_a sign value_b);                          \
    });                                                                        \
  }
HEADSTART_VARIANT_RELATION(==)
HEADSTART_VARIANT_RELATION(!=)
HEADSTART_VARIANT_RELATION(<)
HEADSTART_VARIANT_RELATION(>)
HEADSTART_VARIANT_RELATION(<=)
HEADSTART_VARIANT_RELATION(>=)
// NOLINTEND(bugprone-macro-parentheses)
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
template <class... T>
[[nodiscard]] constexpr auto operator<=>(const variant<T...> &a,
                                         const variant<T...> &b)
    -> detail::common_order<detail::three_way_of<T, T>...> {
  using order = detail::common_order<detail::three_way_of<T, T>...>;
  if (a.index() != b.index() || a.valueless_by_exception()) {
    return a.index() + 1 <=> b.index() + 1;
  }
  return detail::at_index<order, sizeof...(T)>(
      a.index(), [&](auto at) -> order {
        constexpr size_t index = decltype(at)::value;
        const auto &value_a = detail::choice_of<index>(a);
        const auto &value_b = detail::choice_of<index>(b);
        return value_a <=> value_b;
      });
}
#endif

namespace detail {
// A class derived from a variant is visited as that variant.
template <class... T>
constexpr variant<T...> &as_variant(variant<T...> &v) noexcept {
  return v;
}
template <class... T>
constexpr const variant<T...> &as_variant(const variant<T...> &v) noexcept {
  // NOLINTNEXTLINE(bugprone-return-const-ref-from-parameter): see the last one.
  return v;
}
template <class... T>
constexpr variant<T...> &&as_variant(variant<T...> &&v) noexcept {
  return static_cast<variant<T...> &&>(v);
}
template <class... T>
constexpr const variant<T...> &&as_variant(const variant<T...> &&v) noexcept {
  return static_cast<const variant<T...> &&>(v);
}

/// Several indices as one number, as the digits of a number with a base of its
/// own for each place. Then one switch is enough for any number of variants.
template <class... Variants> struct mixed_index {
  static constexpr size_t total =
      (variant_size_v<remove_reference_t<Variants>> * ... * 1);
  static constexpr size_t of(const remove_reference_t<Variants> &...v) {
    size_t all = 0;
    static_cast<void>(
        ((all = (all * variant_size_v<remove_reference_t<Variants>>)+v.index()),
         ..., 0));
    return all;
  }
  static constexpr size_t digit(size_t all, size_t place) {
    const size_t sizes[] = {variant_size_v<remove_reference_t<Variants>>..., 1};
    for (size_t i = sizeof...(Variants) - 1; i > place; --i) {
      all /= sizes[i];
    }
    return all % sizes[place];
  }
};
/// Calls a function with the values of variants that each have one.
template <class R, bool SameType, class F, class... Variants, size_t... Place>
constexpr R visit_values(index_sequence<Place...>, F &&f, Variants &&...v) {
  using mixed = mixed_index<Variants...>;
  return detail::at_index<R, mixed::total>(mixed::of(v...), [&](auto at) -> R {
    [[maybe_unused]] constexpr size_t all = decltype(at)::value;
    static_assert(
        !SameType ||
            is_same_v<R, decltype(detail::invoke(
                             declval<F>(),
                             detail::choice_of<mixed::digit(all, Place)>(
                                 declval<Variants>())...))>,
        "the function has to give the same type for every value");
    return detail::invoke_as<R>(static_cast<F &&>(f),
                                detail::choice_of<mixed::digit(all, Place)>(
                                    static_cast<Variants &&>(v))...);
  });
}
template <class R, bool SameType, class F, class... Variants>
constexpr R visit_checked(F &&f, Variants &&...v) {
  if ((v.valueless_by_exception() || ...)) {
    detail::raise<bad_variant_access>();
  }
  return detail::visit_values<R, SameType>(index_sequence_for<Variants...>(),
                                           static_cast<F &&>(f),
                                           static_cast<Variants &&>(v)...);
}
template <class Variant>
using first_choice = decltype(detail::choice_of<0>(declval<Variant>()));
} // namespace detail

/// Calls a function with the values of all variants and gives back its result.
/// The function has to take every type and give the same one for all of them.
template <int = 0, class F, class... Variants,
          class = void_t<decltype(detail::as_variant(declval<Variants>()))...>>
constexpr decltype(auto) visit(F &&f, Variants &&...v) {
  using result =
      invoke_result_t<F, detail::first_choice<decltype(detail::as_variant(
                             static_cast<Variants &&>(v)))>...>;
  return detail::visit_checked<result, true>(
      static_cast<F &&>(f), detail::as_variant(static_cast<Variants &&>(v))...);
}
/// The same, but the result becomes an R.
template <class R, class F, class... Variants,
          class = void_t<decltype(detail::as_variant(declval<Variants>()))...>>
constexpr R visit(F &&f, Variants &&...v) {
  return detail::visit_checked<R, false>(
      static_cast<F &&>(f), detail::as_variant(static_cast<Variants &&>(v))...);
}

#if defined(__cpp_explicit_this_parameter)
template <class... T>
template <int, class Self, class F>
constexpr decltype(auto) variant<T...>::visit(this Self &&self, F &&f) {
  return headstart::visit(static_cast<F &&>(f), static_cast<Self &&>(self));
}
template <class... T>
template <class R, class Self, class F>
constexpr R variant<T...>::visit(this Self &&self, F &&f) {
  return headstart::visit<R>(static_cast<F &&>(f), static_cast<Self &&>(self));
}
#endif

template <> struct hash<monostate> {
  [[nodiscard]] constexpr size_t operator()(monostate) const noexcept {
    return 0x9e3779b9;
  }
};
namespace detail {
template <class... T> struct hash_of_variant {
  [[nodiscard]] constexpr size_t operator()(const variant<T...> &v) const {
    if (v.valueless_by_exception()) {
      return variant_npos;
    }
    return detail::at_index<size_t, sizeof...(T)>(v.index(), [&](auto at) {
      constexpr size_t index = decltype(at)::value;
      using type = remove_cv_t<nth_type_t<index, T...>>;
      const auto &value = detail::choice_of<index>(v);
      return (hash<type>()(value) * 31) + index;
    });
  }
};
} // namespace detail
template <class... T>
struct hash<variant<T...>>
    : conditional_t<(__is_constructible(hash<remove_cv_t<T>>) && ...),
                    detail::hash_of_variant<T...>, detail::no_hash> {};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
