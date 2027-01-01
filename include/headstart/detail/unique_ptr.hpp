#ifndef HEADSTART_DETAIL_UNIQUE_PTR_HPP
#define HEADSTART_DETAIL_UNIQUE_PTR_HPP

#include "array_types.hpp"
#include "decay.hpp"
#include "hash.hpp"
#include "raise.hpp"
#include "relations.hpp"
#include "swap.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The one owner of an object, who ends it.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
// There are no arrays of void or of int[].
template <class U, class T>
auto rows_convert(int) -> bool_constant<is_convertible_v<U (*)[], T (*)[]>>;
template <class, class> false_type rows_convert(long);
/// Whether an array of U can be used as an array of T. A pointer to a derived
/// class could be a pointer to its base, but not count from there.
template <class U, class T>
inline constexpr bool is_array_like =
    decltype(detail::rows_convert<U, T>(0))::value;
template <class Pointer, class T>
inline constexpr bool points_to_array_like = false;
template <class U, class T>
inline constexpr bool points_to_array_like<U *, T> = is_array_like<U, T>;
} // namespace detail

/// Ends what `new T` made.
template <class T> struct default_delete {
  constexpr default_delete() noexcept = default;
  template <class U, enable_if_t<is_convertible_v<U *, T *>, int> = 0>
  constexpr default_delete(const default_delete<U> &) noexcept {}

  HEADSTART_CONSTEXPR20 void operator()(T *object) const noexcept {
    static_assert(!is_same_v<remove_cv_t<T>, void>,
                  "an object can't be deleted without its type");
    static_cast<void>(sizeof(T)); // An error if T isn't complete.
    delete object;
  }
};
/// Ends what `new T[n]` made.
template <class T> struct default_delete<T[]> {
  constexpr default_delete() noexcept = default;
  template <class U, enable_if_t<detail::is_array_like<U, T>, int> = 0>
  constexpr default_delete(const default_delete<U[]> &) noexcept {}

  template <class U, enable_if_t<detail::is_array_like<U, T>, int> = 0>
  HEADSTART_CONSTEXPR20 void operator()(U *objects) const noexcept {
    static_cast<void>(sizeof(U)); // An error if U isn't complete.
    delete[] objects;
  }
};

namespace detail {
template <class T, class D, class = void> struct pointer_for {
  using type = T *;
};
template <class T, class D>
struct pointer_for<T, D, void_t<typename D::pointer>> {
  using type = typename D::pointer;
};

/// Whether a deleter can be left out.
template <class D>
inline constexpr bool makes_itself =
    is_constructible_v<D> && !is_plain_pointer<D>;
/// Whether the deleter of one unique_ptr becomes that of another.
template <class From, class To>
inline constexpr bool gives_deleter = is_convertible_v<From, To>;
template <class From, class To>
inline constexpr bool gives_deleter<From, To &> = is_same_v<From, To &>;

/// What both kinds of unique_ptr have. An empty deleter takes no room.
template <class Pointer, class D> class sole_owner {
public:
  using pointer = Pointer;
  using deleter_type = D;

  constexpr sole_owner() noexcept : deleter_(), pointer_() {}
  HEADSTART_CONSTEXPR20 explicit sole_owner(pointer object) noexcept
      : deleter_(), pointer_(object) {}
  template <class E>
  HEADSTART_CONSTEXPR20 sole_owner(pointer object, E &&deleter) noexcept
      : deleter_(static_cast<E &&>(deleter)), pointer_(object) {}
  HEADSTART_CONSTEXPR20 sole_owner(sole_owner &&other) noexcept
      : deleter_(static_cast<D &&>(other.deleter_)), pointer_(other.release()) {
  }
  HEADSTART_CONSTEXPR20 sole_owner &operator=(sole_owner &&other) noexcept {
    replace(other.release());
    deleter_ = static_cast<D &&>(other.deleter_);
    return *this;
  }
  HEADSTART_CONSTEXPR20 ~sole_owner() {
    if (static_cast<bool>(pointer_)) {
      deleter_(pointer_);
    }
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 pointer get() const noexcept {
    return pointer_;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 explicit operator bool() const noexcept {
    return static_cast<bool>(pointer_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 D &get_deleter() noexcept {
    return deleter_;
  }
  /// If D is a reference, this gives it without a `const`, too.
  [[nodiscard]] HEADSTART_CONSTEXPR20 const D &get_deleter() const noexcept {
    return deleter_;
  }
  /// Gives the object away. Who takes it has to end it.
  HEADSTART_CONSTEXPR20 pointer release() noexcept {
    pointer old = pointer_;
    pointer_ = pointer();
    return old;
  }

protected:
  /// Owns another object from now on and ends the old one.
  HEADSTART_CONSTEXPR20 void replace(pointer object) noexcept {
    pointer old = pointer_;
    pointer_ = object;
    if (static_cast<bool>(old)) {
      deleter_(old);
    }
  }
  HEADSTART_CONSTEXPR20 void swap_with(sole_owner &other) noexcept {
    detail::swap_values(pointer_, other.pointer_);
    detail::swap_values(deleter_, other.deleter_);
  }

private:
  HEADSTART_NO_UNIQUE_ADDRESS D deleter_;
  pointer pointer_;
};
template <class T, class D>
using sole_owner_of =
    sole_owner<typename pointer_for<T, remove_reference_t<D>>::type, D>;
} // namespace detail

/// Owns an object, and ends it when it ends itself. It can be moved, not
/// copied, and costs no more than a plain pointer.
template <class T, class D = default_delete<T>>
class unique_ptr : public detail::sole_owner_of<T, D> {
  using owner = detail::sole_owner_of<T, D>;

  /// Whether this one can end what the other one owns.
  template <class U, class E>
  static constexpr bool fits =
      !is_unbounded_array_v<U> &&
      is_convertible_v<typename unique_ptr<U, E>::pointer,
                       typename owner::pointer>;

public:
  using element_type = T;
  using typename owner::pointer;

  template <class E = D, enable_if_t<detail::makes_itself<E>, int> = 0>
  constexpr unique_ptr() noexcept {}
  template <class E = D, enable_if_t<detail::makes_itself<E>, int> = 0>
  constexpr unique_ptr(nullptr_t) noexcept {}
  template <class E = D, enable_if_t<detail::makes_itself<E>, int> = 0>
  HEADSTART_CONSTEXPR20 explicit unique_ptr(pointer object) noexcept
      : owner(object) {}
  template <class E = D, enable_if_t<is_constructible_v<E, const E &>, int> = 0>
  HEADSTART_CONSTEXPR20 unique_ptr(pointer object, const D &deleter) noexcept
      : owner(object, deleter) {}
  template <class E = D,
            enable_if_t<!is_lvalue_reference_v<E> && is_constructible_v<E, E>,
                        int> = 0>
  HEADSTART_CONSTEXPR20 unique_ptr(pointer object, D &&deleter) noexcept
      : owner(object, static_cast<D &&>(deleter)) {}
  // The deleter would be a reference to something that ends at once.
  template <class E = D, enable_if_t<is_lvalue_reference_v<E>, int> = 0>
  unique_ptr(pointer, remove_reference_t<D> &&) = delete;
  template <class U, class E,
            enable_if_t<fits<U, E> && detail::gives_deleter<E, D>, int> = 0>
  HEADSTART_CONSTEXPR20 unique_ptr(unique_ptr<U, E> &&other) noexcept
      : owner(other.release(), static_cast<E &&>(other.get_deleter())) {}

  template <class U, class E,
            bool Yes = fits<U, E> && __is_assignable(D &, E &&),
            enable_if_t<Yes, int> = 0>
  HEADSTART_CONSTEXPR20 unique_ptr &
  operator=(unique_ptr<U, E> &&other) noexcept {
    reset(other.release());
    this->get_deleter() = static_cast<E &&>(other.get_deleter());
    return *this;
  }
  HEADSTART_CONSTEXPR20 unique_ptr &operator=(nullptr_t) noexcept {
    reset();
    return *this;
  }

  template <class U = T, enable_if_t<!is_same_v<remove_cv_t<U>, void>, int> = 0>
  [[nodiscard]] HEADSTART_CONSTEXPR20 typename detail::add_reference<U>::lvalue
  operator*() const noexcept(noexcept(*declval<pointer>())) {
    HEADSTART_EXPECT(this->get() != nullptr, "an empty unique_ptr has no *");
    return *this->get();
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 pointer operator->() const noexcept {
    HEADSTART_EXPECT(this->get() != nullptr, "an empty unique_ptr has no ->");
    return this->get();
  }

  HEADSTART_CONSTEXPR20 void reset(pointer object = pointer()) noexcept {
    this->replace(object);
  }
  HEADSTART_CONSTEXPR20 void swap(unique_ptr &other) noexcept {
    this->swap_with(other);
  }
};

/// Owns the objects of `new T[n]`.
template <class T, class D>
class unique_ptr<T[], D> : public detail::sole_owner_of<T, D> {
  using owner = detail::sole_owner_of<T, D>;

  /// Whether a pointer of this type can be the first object of the array.
  template <class Pointer>
  static constexpr bool starts = is_same_v<Pointer, typename owner::pointer> ||
                                 (is_same_v<typename owner::pointer, T *> &&
                                  detail::points_to_array_like<Pointer, T>);
  template <class U, class E>
  static constexpr bool fits =
      is_unbounded_array_v<U> && is_same_v<typename owner::pointer, T *> &&
      is_same_v<typename unique_ptr<U, E>::pointer,
                typename unique_ptr<U, E>::element_type *> &&
      detail::is_array_like<typename unique_ptr<U, E>::element_type, T>;

public:
  using element_type = T;
  using typename owner::pointer;

  template <class E = D, enable_if_t<detail::makes_itself<E>, int> = 0>
  constexpr unique_ptr() noexcept {}
  template <class E = D, enable_if_t<detail::makes_itself<E>, int> = 0>
  constexpr unique_ptr(nullptr_t) noexcept {}
  template <class Pointer, class E = D,
            enable_if_t<starts<Pointer> && detail::makes_itself<E>, int> = 0>
  HEADSTART_CONSTEXPR20 explicit unique_ptr(Pointer first) noexcept
      : owner(first) {}
  template <class Pointer, class E = D,
            enable_if_t<(starts<Pointer> || is_same_v<Pointer, nullptr_t>) &&
                            is_constructible_v<E, const E &>,
                        int> = 0>
  HEADSTART_CONSTEXPR20 unique_ptr(Pointer first, const D &deleter) noexcept
      : owner(first, deleter) {}
  template <
      class Pointer, class E = D,
      enable_if_t<(starts<Pointer> || is_same_v<Pointer, nullptr_t>) &&
                      !is_lvalue_reference_v<E> && is_constructible_v<E, E>,
                  int> = 0>
  HEADSTART_CONSTEXPR20 unique_ptr(Pointer first, D &&deleter) noexcept
      : owner(first, static_cast<D &&>(deleter)) {}
  template <class Pointer, class E = D,
            enable_if_t<is_lvalue_reference_v<E>, int> = 0>
  unique_ptr(Pointer, remove_reference_t<D> &&) = delete;
  template <class U, class E,
            enable_if_t<fits<U, E> && detail::gives_deleter<E, D>, int> = 0>
  HEADSTART_CONSTEXPR20 unique_ptr(unique_ptr<U, E> &&other) noexcept
      : owner(other.release(), static_cast<E &&>(other.get_deleter())) {}

  template <class U, class E,
            bool Yes = fits<U, E> && __is_assignable(D &, E &&),
            enable_if_t<Yes, int> = 0>
  HEADSTART_CONSTEXPR20 unique_ptr &
  operator=(unique_ptr<U, E> &&other) noexcept {
    this->replace(other.release());
    this->get_deleter() = static_cast<E &&>(other.get_deleter());
    return *this;
  }
  HEADSTART_CONSTEXPR20 unique_ptr &operator=(nullptr_t) noexcept {
    reset();
    return *this;
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 T &operator[](size_t i) const {
    HEADSTART_EXPECT(this->get() != nullptr, "an empty unique_ptr has no []");
    return this->get()[i];
  }

  HEADSTART_CONSTEXPR20 void reset(nullptr_t = nullptr) noexcept {
    this->replace(pointer());
  }
  template <class Pointer, enable_if_t<starts<Pointer>, int> = 0>
  HEADSTART_CONSTEXPR20 void reset(Pointer first) noexcept {
    this->replace(first);
  }
  HEADSTART_CONSTEXPR20 void swap(unique_ptr &other) noexcept {
    this->swap_with(other);
  }
};

template <class T, class D, enable_if_t<is_swappable_v<D>, int> = 0>
HEADSTART_CONSTEXPR20 void swap(unique_ptr<T, D> &a,
                                unique_ptr<T, D> &b) noexcept {
  a.swap(b);
}

/// Makes an object and gives it to its owner.
template <class T, class... Args, enable_if_t<!is_array_v<T>, int> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 unique_ptr<T> make_unique(Args &&...args) {
  return unique_ptr<T>(new T(static_cast<Args &&>(args)...));
}
/// Makes this many objects of nothing. Numbers are 0.
template <class T, enable_if_t<is_unbounded_array_v<T>, int> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 unique_ptr<T> make_unique(size_t count) {
  using element = remove_extent_t<T>;
#if HEADSTART_MSVC && HEADSTART_CONCEPTS
  // There only {} is a constant. It can't call an explicit constructor.
  if constexpr (requires(void (&take)(const element &)) { take({}); }) {
    return unique_ptr<T>(new element[count]{});
  } else
#endif
  {
    return unique_ptr<T>(new element[count]());
  }
}
template <class T, class... Args, enable_if_t<is_bounded_array_v<T>, int> = 0>
void make_unique(Args &&...) = delete;

/// Makes an object without a value: a number may be anything.
template <class T, enable_if_t<!is_array_v<T>, int> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 unique_ptr<T> make_unique_for_overwrite() {
  return unique_ptr<T>(new T);
}
template <class T, enable_if_t<is_unbounded_array_v<T>, int> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 unique_ptr<T>
make_unique_for_overwrite(size_t count) {
  return unique_ptr<T>(new remove_extent_t<T>[count]);
}
template <class T, class... Args, enable_if_t<is_bounded_array_v<T>, int> = 0>
void make_unique_for_overwrite(Args &&...) = delete;

HEADSTART_POINTER_RELATIONS(unique_ptr);

template <class T, class D>
struct hash<unique_ptr<T, D>> : detail::hash_of_owner<unique_ptr<T, D>> {};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
