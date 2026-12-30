#ifndef HEADSTART_DETAIL_FUNCTION_HPP
#define HEADSTART_DETAIL_FUNCTION_HPP

#include "construct.hpp"
#include "decay.hpp"
#include "invoke.hpp"
#include "raise.hpp"
#include <typeinfo>

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {

/// What an empty function throws when it is called.
class bad_function_call : public exception {
public:
  constexpr bad_function_call() noexcept = default;
  constexpr bad_function_call(const bad_function_call &) noexcept = default;
  bad_function_call &operator=(const bad_function_call &) noexcept = default;
  // GCC before version 13 finds it in a constant only if it has a body.
  // NOLINTNEXTLINE(modernize-use-equals-default)
  HEADSTART_CONSTEXPR20 ~bad_function_call() override {}
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *
  what() const noexcept override {
    return "headstart::bad_function_call";
  }
};

namespace detail {
/// Something to call, in memory of its own.
struct callable_base {};
template <class F> struct callable_box : callable_base {
  F function;
  template <class From>
  constexpr explicit callable_box(int, From &&from)
      : function(static_cast<From &&>(from)) {}
};

/// Where a function keeps what it calls. Small objects are in the bytes.
union callable_space {
  callable_base *box = nullptr;
  alignas(void *) unsigned char bytes[2 * sizeof(void *)];
};

/// What a function has to know about the type that it keeps.
struct callable_facts {
  void (*copy)(callable_space &to, const callable_space &from);
  void (*destroy)(callable_space &);
  bool is_small;
  bool is_nothing;
#ifdef __cpp_rtti
  const std::type_info *type;
#endif
};

/// How a function keeps an F. One without data isn't kept at all but made anew
/// for each call. A small one that is only bytes stays inside. All others, and
/// in a constant the small ones too, get memory of their own.
template <class F> struct callable {
  static constexpr bool is_nothing = __is_empty(F) &&
                                     __is_trivially_copyable(F) &&
                                     __is_trivially_constructible(F);
  static constexpr bool is_small = __is_trivially_copyable(F) &&
                                   sizeof(F) <= sizeof(callable_space) &&
                                   alignof(F) <= alignof(callable_space);

  static constexpr F &at(const callable_space &space) noexcept {
    if constexpr (is_small) {
      if (!__builtin_is_constant_evaluated()) {
        return *reinterpret_cast<F *>(const_cast<unsigned char *>(space.bytes));
      }
    }
    return static_cast<callable_box<F> *>(space.box)->function;
  }
  template <class From>
  static constexpr void make(callable_space &space, From &&from) {
    if constexpr (is_nothing) {
      return;
    } else if constexpr (is_small) {
      if (!__builtin_is_constant_evaluated()) {
        ::new (placement{}, static_cast<void *>(space.bytes))
            F(static_cast<From &&>(from));
        return;
      }
    }
    space.box = new callable_box<F>(0, static_cast<From &&>(from));
  }
  static constexpr void copy(callable_space &to, const callable_space &from) {
    callable::make(to, static_cast<const F &>(callable::at(from)));
  }
  static constexpr void destroy(callable_space &space) {
    delete static_cast<callable_box<F> *>(space.box);
  }
  static constexpr callable_facts facts = {copy, destroy, is_small, is_nothing,
#ifdef __cpp_rtti
                                           &typeid(F)
#endif
  };
};

/// Objects are passed on by reference, all else as it is.
template <class T>
inline constexpr bool is_class_or_union = __is_class(T) || __is_union(T);
template <class T> using passed = conditional_t<is_class_or_union<T>, T &&, T>;

template <class R, class F, class... Args>
constexpr R invoke_as(F &&function, Args &&...args) {
  if constexpr (is_same_v<remove_cv_t<R>, void>) {
    static_cast<void>(detail::invoke(static_cast<F &&>(function),
                                     static_cast<Args &&>(args)...));
  } else {
    return detail::invoke(static_cast<F &&>(function),
                          static_cast<Args &&>(args)...);
  }
}
template <class F, class R, class... Args>
constexpr R call_kept([[maybe_unused]] const callable_space &space,
                      passed<Args>... args) {
  if constexpr (callable<F>::is_nothing) {
    F function{};
    return detail::invoke_as<R>(function, static_cast<Args &&>(args)...);
  } else {
    return detail::invoke_as<R>(callable<F>::at(space),
                                static_cast<Args &&>(args)...);
  }
}

template <class T> struct call_signature;
template <class R, class... Args, bool Quiet>
struct call_signature<R (*)(Args...) noexcept(Quiet)> {
  using type = R(Args...);
};
#define HEADSTART_CALL_SIGNATURE(...)                                          \
  template <class R, class T, class... Args, bool Quiet>                       \
  struct call_signature<R (T::*)(Args...) __VA_ARGS__ noexcept(Quiet)> {       \
    using type = R(Args...);                                                   \
  }
HEADSTART_CALL_SIGNATURE();
HEADSTART_CALL_SIGNATURE(const);
HEADSTART_CALL_SIGNATURE(volatile);
HEADSTART_CALL_SIGNATURE(const volatile);
HEADSTART_CALL_SIGNATURE(&);
HEADSTART_CALL_SIGNATURE(const &);
HEADSTART_CALL_SIGNATURE(volatile &);
HEADSTART_CALL_SIGNATURE(const volatile &);

template <class T> inline constexpr bool can_be_null = false;
template <class T> inline constexpr bool can_be_null<T *> = true;
template <class T, class Class>
inline constexpr bool can_be_null<T Class::*> = true;
template <class T> constexpr bool is_null(const T &function) noexcept {
  return !function;
}
} // namespace detail

template <class Signature> class function;
namespace detail {
template <class Signature>
inline constexpr bool can_be_null<headstart::function<Signature>> = true;
} // namespace detail

/// Keeps anything that can be called with these arguments, and calls it.
template <class R, class... Args> class function<R(Args...)> {
public:
  using result_type = R;

  constexpr function() noexcept = default;
  constexpr function(nullptr_t) noexcept {}
  HEADSTART_CONSTEXPR20 function(const function &other)
      : call_(other.call_), facts_(other.facts_) {
    if (is_only_bytes()) {
      space_ = other.space_;
    } else {
      facts_->copy(space_, other.space_);
    }
  }
  constexpr function(function &&other) noexcept
      : space_(other.space_), call_(other.call_), facts_(other.facts_) {
    other.forget();
  }
  template <class F, class Kept = decay_t<F>,
            enable_if_t<!is_same_v<remove_cvref_t<F>, function>, int> = 0,
            enable_if_t<is_invocable_r_v<R, Kept &, Args...>, int> = 0>
  HEADSTART_CONSTEXPR20 function(F &&from) {
    static_assert(__is_constructible(Kept, const Kept &),
                  "a function can be copied, so what it keeps must be, too");
    if constexpr (detail::can_be_null<Kept>) {
      if (detail::is_null<Kept>(from)) {
        return;
      }
    }
    detail::callable<Kept>::make(space_, static_cast<F &&>(from));
    call_ = detail::call_kept<Kept, R, Args...>;
    facts_ = &detail::callable<Kept>::facts;
  }
  HEADSTART_CONSTEXPR20 ~function() { reset(); }

  // NOLINTNEXTLINE(bugprone-unhandled-self-assignment): the copy comes first.
  HEADSTART_CONSTEXPR20 function &operator=(const function &other) {
    function(other).swap(*this);
    return *this;
  }
  HEADSTART_CONSTEXPR20 function &operator=(function &&other) noexcept {
    if (this != &other) {
      reset();
      space_ = other.space_;
      call_ = other.call_;
      facts_ = other.facts_;
      other.forget();
    }
    return *this;
  }
  HEADSTART_CONSTEXPR20 function &operator=(nullptr_t) noexcept {
    reset();
    forget();
    return *this;
  }
  template <class F,
            enable_if_t<!is_same_v<remove_cvref_t<F>, function>, int> = 0,
            enable_if_t<is_invocable_r_v<R, decay_t<F> &, Args...>, int> = 0>
  HEADSTART_CONSTEXPR20 function &operator=(F &&from) {
    function(static_cast<F &&>(from)).swap(*this);
    return *this;
  }
  template <class F>
  constexpr function &operator=(reference_wrapper<F> from) noexcept {
    function(from).swap(*this);
    return *this;
  }

  constexpr void swap(function &other) noexcept {
    const function_state old = {space_, call_, facts_};
    space_ = other.space_;
    call_ = other.call_;
    facts_ = other.facts_;
    other.space_ = old.space;
    other.call_ = old.call;
    other.facts_ = old.facts;
  }

  /// Whether there is something to call.
  [[nodiscard]] constexpr explicit operator bool() const noexcept {
    return facts_ != nullptr;
  }

  constexpr R operator()(Args... args) const {
    if (facts_ == nullptr) {
      detail::raise<bad_function_call>();
    }
    return call_(space_, static_cast<Args &&>(args)...);
  }

#ifdef __cpp_rtti
  [[nodiscard]] const std::type_info &target_type() const noexcept {
    return facts_ != nullptr ? *facts_->type : typeid(void);
  }
#endif
  /// What is kept, if it is a T.
  template <class T> [[nodiscard]] constexpr T *target() noexcept {
    return const_cast<T *>(static_cast<const function *>(this)->target<T>());
  }
  template <class T> [[nodiscard]] constexpr const T *target() const noexcept {
    if constexpr (is_invocable_r_v<R, T &, Args...> &&
                  !detail::callable<T>::is_nothing) {
      if (facts_ == &detail::callable<T>::facts) {
        return __builtin_addressof(detail::callable<T>::at(space_));
      }
    } else if constexpr (is_invocable_r_v<R, T &, Args...>) {
      if (facts_ == &detail::callable<T>::facts) {
        return &nothing<T>;
      }
    }
    return nullptr;
  }

private:
  using call_type = R(const detail::callable_space &, detail::passed<Args>...);
  struct function_state {
    detail::callable_space space;
    call_type *call;
    const detail::callable_facts *facts;
  };
  template <class T> static constexpr T nothing{};

  [[nodiscard]] constexpr bool is_only_bytes() const noexcept {
    return facts_ == nullptr || facts_->is_nothing ||
           (facts_->is_small && !__builtin_is_constant_evaluated());
  }
  constexpr void reset() noexcept {
    if (!is_only_bytes()) {
      facts_->destroy(space_);
    }
  }
  constexpr void forget() noexcept {
    call_ = nullptr;
    facts_ = nullptr;
  }

  detail::callable_space space_;
  call_type *call_ = nullptr;
  const detail::callable_facts *facts_ = nullptr;
};
template <class R, class... Args>
function(R (*)(Args...)) -> function<R(Args...)>;
template <class F, class Signature = typename detail::call_signature<
                       decltype(&F::operator())>::type>
function(F) -> function<Signature>;

template <class Signature>
constexpr void swap(function<Signature> &a, function<Signature> &b) noexcept {
  a.swap(b);
}
template <class Signature>
[[nodiscard]] constexpr bool operator==(const function<Signature> &f,
                                        nullptr_t) noexcept {
  return !f;
}
#if !HEADSTART_SPACESHIP
template <class Signature>
[[nodiscard]] constexpr bool operator==(nullptr_t,
                                        const function<Signature> &f) noexcept {
  return !f;
}
template <class Signature>
[[nodiscard]] constexpr bool operator!=(const function<Signature> &f,
                                        nullptr_t) noexcept {
  return static_cast<bool>(f);
}
template <class Signature>
[[nodiscard]] constexpr bool operator!=(nullptr_t,
                                        const function<Signature> &f) noexcept {
  return static_cast<bool>(f);
}
#endif

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
