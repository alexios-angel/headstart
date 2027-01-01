#ifndef HEADSTART_DETAIL_ALLOCATOR_TRAITS_HPP
#define HEADSTART_DETAIL_ALLOCATOR_TRAITS_HPP

#include "allocator.hpp"
#include "arithmetic.hpp"
#include "pointer_traits.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What an allocator has, and what stands in for the parts that it leaves out.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

// The type that an allocator gives a name to. If it has none, that is the
// `type` of another class, which nobody looks at otherwise.
// NOLINTBEGIN(bugprone-macro-parentheses)
#define HEADSTART_MEMBER_OR(name)                                              \
  template <class A, class Other, class = void> struct name##_or : Other {};   \
  template <class A, class Other>                                              \
  struct name##_or<A, Other, void_t<typename A::name>> {                       \
    using type = typename A::name;                                             \
  }
// NOLINTEND(bugprone-macro-parentheses)
HEADSTART_MEMBER_OR(pointer);
HEADSTART_MEMBER_OR(const_pointer);
HEADSTART_MEMBER_OR(void_pointer);
HEADSTART_MEMBER_OR(const_void_pointer);
HEADSTART_MEMBER_OR(difference_type);
HEADSTART_MEMBER_OR(size_type);
HEADSTART_MEMBER_OR(propagate_on_container_copy_assignment);
HEADSTART_MEMBER_OR(propagate_on_container_move_assignment);
HEADSTART_MEMBER_OR(propagate_on_container_swap);
HEADSTART_MEMBER_OR(is_always_equal);
#undef HEADSTART_MEMBER_OR

/// The same kind of pointer to something else.
template <class Pointer, class U> struct pointer_to_other {
  using type = typename pointer_traits<Pointer>::template rebind<U>;
};
template <class Pointer> struct difference_of {
  using type = typename pointer_traits<Pointer>::difference_type;
};

template <class A, class U, class = void>
struct rebound_allocator : replace_argument<A, U> {};
template <class A, class U>
struct rebound_allocator<A, U, void_t<typename A::template rebind<U>::other>> {
  using type = typename A::template rebind<U>::other;
};

template <class T> struct unsigned_like {
  using type = unsigned_of<T>;
};

// Whether an allocator has a function for this.
template <class A, class T, class... Args>
auto has_construct(int)
    -> decltype(static_cast<void>(declval<A &>().construct(declval<T *>(),
                                                           declval<Args>()...)),
                true_type());
template <class, class, class...> false_type has_construct(long);
template <class A, class T>
auto has_destroy(int)
    -> decltype(static_cast<void>(declval<A &>().destroy(declval<T *>())),
                true_type());
template <class, class> false_type has_destroy(long);
template <class A>
auto has_max_size(int)
    -> decltype(static_cast<void>(declval<const A &>().max_size()),
                true_type());
template <class> false_type has_max_size(long);
template <class A>
auto has_selection(int)
    -> decltype(static_cast<void>(declval<const A &>()
                                      .select_on_container_copy_construction()),
                true_type());
template <class> false_type has_selection(long);
template <class A, class Size, class Hint>
auto has_hint(int)
    -> decltype(static_cast<void>(declval<A &>().allocate(declval<Size>(),
                                                          declval<Hint>())),
                true_type());
template <class, class, class> false_type has_hint(long);
template <class A, class Size>
auto has_at_least(int)
    -> decltype(static_cast<void>(
                    declval<A &>().allocate_at_least(declval<Size>())),
                true_type());
template <class, class> false_type has_at_least(long);

template <class A>
auto has_allocate(int)
    -> bool_constant<!is_same_v<typename A::value_type,
                                decltype(declval<A &>().allocate(size_t()))>>;
template <class> false_type has_allocate(long);

/// Whether a type looks like an allocator. It asks a function, because a
/// container may have an allocate() that is private. GCC 10 takes that for an
/// error in a specialisation, and Visual Studio can use it in a deduction
/// guide.
template <class A>
inline constexpr bool is_allocator =
    decltype(detail::has_allocate<A>(0))::value;
/// Keeps a function out for all but allocators.
template <class A> using if_allocator = enable_if_t<is_allocator<A>, int>;

/// Keeps out the constructor without arguments of a container if one of its
/// parts has none, as the allocator of an arena. Otherwise the container would
/// say that it has one, and whoever believes it gets an error.
template <class... T>
inline constexpr bool all_begin = (is_constructible_v<T> && ...);
template <class... T> using if_begin = enable_if_t<all_begin<T...>, int>;
} // namespace detail

/// Everything that a container needs of its allocator, which has to have only
/// value_type, allocate and deallocate.
template <class Alloc> struct allocator_traits {
  using allocator_type = Alloc;
  using value_type = typename Alloc::value_type;
  using pointer =
      typename detail::pointer_or<Alloc, type_identity<value_type *>>::type;
  using const_pointer = typename detail::const_pointer_or<
      Alloc, detail::pointer_to_other<pointer, const value_type>>::type;
  using void_pointer = typename detail::void_pointer_or<
      Alloc, detail::pointer_to_other<pointer, void>>::type;
  using const_void_pointer = typename detail::const_void_pointer_or<
      Alloc, detail::pointer_to_other<pointer, const void>>::type;
  using difference_type =
      typename detail::difference_type_or<Alloc,
                                          detail::difference_of<pointer>>::type;
  using size_type = typename detail::size_type_or<
      Alloc, detail::unsigned_like<difference_type>>::type;
  using propagate_on_container_copy_assignment =
      typename detail::propagate_on_container_copy_assignment_or<
          Alloc, false_type>::type;
  using propagate_on_container_move_assignment =
      typename detail::propagate_on_container_move_assignment_or<
          Alloc, false_type>::type;
  using propagate_on_container_swap =
      typename detail::propagate_on_container_swap_or<Alloc, false_type>::type;
  using is_always_equal = typename detail::is_always_equal_or<
      Alloc, bool_constant<__is_empty(Alloc)>>::type;
  template <class U>
  using rebind_alloc = typename detail::rebound_allocator<Alloc, U>::type;
  template <class U> using rebind_traits = allocator_traits<rebind_alloc<U>>;

  [[nodiscard]] static constexpr pointer allocate(Alloc &alloc,
                                                  size_type count) {
    return alloc.allocate(count);
  }
  /// The hint is a place near which the memory should be.
  [[nodiscard]] static constexpr pointer
  allocate(Alloc &alloc, size_type count,
           [[maybe_unused]] const_void_pointer hint) {
    if constexpr (decltype(detail::has_hint<Alloc, size_type,
                                            const_void_pointer>(0))::value) {
      return alloc.allocate(count, hint);
    } else {
      return alloc.allocate(count);
    }
  }
  [[nodiscard]] static constexpr allocation_result<pointer, size_type>
  allocate_at_least(Alloc &alloc, size_type count) {
    if constexpr (decltype(detail::has_at_least<Alloc, size_type>(0))::value) {
      const auto got = alloc.allocate_at_least(count);
      return {got.ptr, got.count};
    } else {
      return {alloc.allocate(count), count};
    }
  }
  static constexpr void deallocate(Alloc &alloc, pointer place,
                                   size_type count) {
    alloc.deallocate(place, count);
  }

  template <class T, class... Args>
  static constexpr void construct([[maybe_unused]] Alloc &alloc, T *place,
                                  Args &&...args) {
    if constexpr (decltype(detail::has_construct<Alloc, T, Args...>(
                      0))::value) {
      alloc.construct(place, static_cast<Args &&>(args)...);
    } else {
      detail::make(place, static_cast<Args &&>(args)...);
    }
  }
  template <class T>
  static constexpr void destroy([[maybe_unused]] Alloc &alloc, T *place) {
    if constexpr (decltype(detail::has_destroy<Alloc, T>(0))::value) {
      alloc.destroy(place);
      detail::leave_memory(place);
    } else {
      detail::unmake(*place);
    }
  }
  [[nodiscard]] static constexpr size_type
  max_size([[maybe_unused]] const Alloc &alloc) noexcept {
    if constexpr (decltype(detail::has_max_size<Alloc>(0))::value) {
      return alloc.max_size();
    } else {
      return static_cast<size_type>(-1) / sizeof(value_type);
    }
  }
  [[nodiscard]] static constexpr Alloc
  select_on_container_copy_construction(const Alloc &alloc) {
    if constexpr (decltype(detail::has_selection<Alloc>(0))::value) {
      return alloc.select_on_container_copy_construction();
    } else {
      return alloc;
    }
  }
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
