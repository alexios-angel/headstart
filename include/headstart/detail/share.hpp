#ifndef HEADSTART_DETAIL_SHARE_HPP
#define HEADSTART_DETAIL_SHARE_HPP

#include "shared_ptr.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Making objects with several owners, and other pointers to them.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

template <class T> using if_one = enable_if_t<!is_array_v<T>, int>;
template <class T> using if_row = enable_if_t<is_unbounded_array_v<T>, int>;
template <class T> using if_array = enable_if_t<is_bounded_array_v<T>, int>;
template <class T> using if_sized = enable_if_t<!is_unbounded_array_v<T>, int>;

/// What an array consists of in the end, without const.
template <class T> using innermost = remove_cv_t<remove_all_extents_t<T>>;
template <class T> using own_maker = allocator<innermost<T>>;
template <class T, class Alloc>
using maker_of =
    typename allocator_traits<Alloc>::template rebind_alloc<innermost<T>>;

template <class T> inline constexpr size_t length_of = 0;
template <class T, size_t N> inline constexpr size_t length_of<T[N]> = N;

/// Makes an object and its count, and gives the first owner. For an array the
/// first argument is its length.
template <class T, class Alloc, class Maker, class... Args>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
share(const Alloc &alloc, const Maker &maker, Args &&...args) {
  using object = remove_cv_t<remove_extent_t<T>>;
  if constexpr (is_array_v<T>) {
    return share_access::own<T>(count_of_row<object, Alloc, Maker>::make(
        alloc, maker, static_cast<Args &&>(args)...));
  } else {
    return share_access::own<T>(
        detail::make_count<count_around<object, Alloc, Maker>>(
            alloc, maker, static_cast<Args &&>(args)...));
  }
}
} // namespace detail

/// Makes an object for shared_ptr. The object and the count of its owners are
/// in one piece of memory, which comes from the allocator.
template <class T, class Alloc, class... Args, detail::if_one<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
allocate_shared(const Alloc &alloc, Args &&...args) {
  return detail::share<T>(alloc, detail::maker_of<T, Alloc>(alloc),
                          static_cast<Args &&>(args)...);
}
/// Makes an array for shared_ptr<T[N]>. Numbers are 0.
template <class T, class Alloc, detail::if_array<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
allocate_shared(const Alloc &alloc) {
  return detail::share<T>(alloc, detail::maker_of<T, Alloc>(alloc),
                          detail::length_of<T>);
}
/// Makes an array with copies of one value.
template <class T, class Alloc, detail::if_array<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
allocate_shared(const Alloc &alloc, const remove_extent_t<T> &value) {
  return detail::share<T>(alloc, detail::maker_of<T, Alloc>(alloc),
                          detail::length_of<T>,
                          detail::same_everywhere<remove_extent_t<T>>{value});
}
/// Makes an array of this length for shared_ptr<T[]>. Numbers are 0.
template <class T, class Alloc, detail::if_row<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
allocate_shared(const Alloc &alloc, size_t count) {
  return detail::share<T>(alloc, detail::maker_of<T, Alloc>(alloc), count);
}
template <class T, class Alloc, detail::if_row<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
allocate_shared(const Alloc &alloc, size_t count,
                const remove_extent_t<T> &value) {
  return detail::share<T>(alloc, detail::maker_of<T, Alloc>(alloc), count,
                          detail::same_everywhere<remove_extent_t<T>>{value});
}
/// The same without a value: a number may be anything.
template <class T, class Alloc, detail::if_sized<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
allocate_shared_for_overwrite(const Alloc &alloc) {
  if constexpr (is_array_v<T>) {
    return detail::share<T>(alloc, detail::own_maker<T>(), detail::length_of<T>,
                            detail::left_empty());
  } else {
    return detail::share<T>(alloc, detail::own_maker<T>(),
                            detail::left_empty());
  }
}
template <class T, class Alloc, detail::if_row<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
allocate_shared_for_overwrite(const Alloc &alloc, size_t count) {
  return detail::share<T>(alloc, detail::own_maker<T>(), count,
                          detail::left_empty());
}

/// The same as allocate_shared(), with memory of `new`.
template <class T, class... Args, detail::if_one<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T> make_shared(Args &&...args) {
  return headstart::allocate_shared<T>(detail::own_maker<T>(),
                                       static_cast<Args &&>(args)...);
}
template <class T, detail::if_array<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T> make_shared() {
  return headstart::allocate_shared<T>(detail::own_maker<T>());
}
template <class T, detail::if_array<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
make_shared(const remove_extent_t<T> &value) {
  return headstart::allocate_shared<T>(detail::own_maker<T>(), value);
}
template <class T, detail::if_row<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T> make_shared(size_t count) {
  return headstart::allocate_shared<T>(detail::own_maker<T>(), count);
}
template <class T, detail::if_row<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
make_shared(size_t count, const remove_extent_t<T> &value) {
  return headstart::allocate_shared<T>(detail::own_maker<T>(), count, value);
}
template <class T, detail::if_sized<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T> make_shared_for_overwrite() {
  return headstart::allocate_shared_for_overwrite<T>(detail::own_maker<T>());
}
template <class T, detail::if_row<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
make_shared_for_overwrite(size_t count) {
  return headstart::allocate_shared_for_overwrite<T>(detail::own_maker<T>(),
                                                     count);
}

/// The same owners, with a pointer of another type: that of a base class or a
/// derived one.
template <class T, class U>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
static_pointer_cast(const shared_ptr<U> &from) noexcept {
  using object = typename shared_ptr<T>::element_type;
  return shared_ptr<T>(from, static_cast<object *>(from.get()));
}
template <class T, class U>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
static_pointer_cast(shared_ptr<U> &&from) noexcept {
  using object = typename shared_ptr<T>::element_type;
  return shared_ptr<T>(static_cast<shared_ptr<U> &&>(from),
                       static_cast<object *>(from.get()));
}
/// The same owners, with a pointer that has another `const`.
template <class T, class U>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
const_pointer_cast(const shared_ptr<U> &from) noexcept {
  using object = typename shared_ptr<T>::element_type;
  return shared_ptr<T>(from, const_cast<object *>(from.get()));
}
template <class T, class U>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
const_pointer_cast(shared_ptr<U> &&from) noexcept {
  using object = typename shared_ptr<T>::element_type;
  return shared_ptr<T>(static_cast<shared_ptr<U> &&>(from),
                       const_cast<object *>(from.get()));
}
/// The same owners, with a pointer of any other type.
template <class T, class U>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
reinterpret_pointer_cast(const shared_ptr<U> &from) noexcept {
  using object = typename shared_ptr<T>::element_type;
  return shared_ptr<T>(from, reinterpret_cast<object *>(from.get()));
}
template <class T, class U>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
reinterpret_pointer_cast(shared_ptr<U> &&from) noexcept {
  using object = typename shared_ptr<T>::element_type;
  return shared_ptr<T>(static_cast<shared_ptr<U> &&>(from),
                       reinterpret_cast<object *>(from.get()));
}
namespace detail {
/// In a constant the dynamic_cast of GCC finds no derived object, unless it
/// sees where the pointer to the base was made. That would be a wrong answer.
template <class T, class U>
[[nodiscard]] HEADSTART_CONSTEXPR20 T *find_derived(U *object) noexcept {
  T *const found = dynamic_cast<T *>(object);
#if HEADSTART_GCC && HEADSTART_CONSTANT_MEMORY
  if (__builtin_is_constant_evaluated() && found == nullptr &&
      object != nullptr) {
    detail::fail("GCC can't do a dynamic_cast in a constant");
  }
#endif
  return found;
}
} // namespace detail
/// Gives an empty shared_ptr if the object has another type.
template <class T, class U>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
dynamic_pointer_cast(const shared_ptr<U> &from) noexcept {
  auto *const object =
      detail::find_derived<typename shared_ptr<T>::element_type>(from.get());
  return object == nullptr ? shared_ptr<T>() : shared_ptr<T>(from, object);
}
template <class T, class U>
[[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T>
dynamic_pointer_cast(shared_ptr<U> &&from) noexcept {
  auto *const object =
      detail::find_derived<typename shared_ptr<T>::element_type>(from.get());
  return object == nullptr
             ? shared_ptr<T>()
             : shared_ptr<T>(static_cast<shared_ptr<U> &&>(from), object);
}

/// The deleter that a shared_ptr was made with, if it is a D.
template <class D, class T>
[[nodiscard]] HEADSTART_CONSTEXPR20 D *
get_deleter(const shared_ptr<T> &owner) noexcept {
  using type = remove_cv_t<D>;
  detail::shared_count *const count = detail::share_access::count(owner);
  if (count == nullptr || count->deleter_mark() != &detail::mark_of<type>) {
    return nullptr;
  }
  return __builtin_addressof(
      static_cast<detail::count_with_deleter<type> *>(count)->deleter());
}

namespace detail {
struct by_owner {
  template <class A, class B>
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool
  operator()(const A &a, const B &b) const noexcept {
    return a.owner_before(b);
  }
};
} // namespace detail
/// Sorts a shared_ptr or weak_ptr by its owners. Those of one object are equal.
template <class T = void> struct owner_less;
template <> struct owner_less<void> : detail::by_owner {
  using is_transparent = void;
};
template <class T> struct owner_less<shared_ptr<T>> : detail::by_owner {};
template <class T> struct owner_less<weak_ptr<T>> : detail::by_owner {};
/// Finds a shared_ptr or weak_ptr by its owners in a table.
struct owner_hash {
  using is_transparent = void;
  template <class Owner>
  [[nodiscard]] size_t operator()(const Owner &owner) const noexcept {
    return owner.owner_hash();
  }
};
struct owner_equal {
  using is_transparent = void;
  template <class A, class B>
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool
  operator()(const A &a, const B &b) const noexcept {
    return a.owner_equal(b);
  }
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
