// What the types of <mutex> promise.
#include "check.hpp"

#include <headstart/mutex.hpp>
#include <headstart/type_traits.hpp>

namespace hs = headstart;

// A mutex is ready before any code of the program runs, and needs no end.
static hs::mutex global_door;
static hs::once_flag global_flag;
static_assert(hs::is_trivially_destructible_v<hs::mutex>);
static_assert(hs::is_trivially_destructible_v<hs::recursive_timed_mutex>);
static_assert(sizeof(hs::mutex) == 4 && sizeof(hs::timed_mutex) == 4);

template <class T>
static constexpr bool stays_where_it_is =
    !__is_constructible(T, T &&) && !__is_constructible(T, const T &) &&
    !__is_assignable(T &, T &&) && !__is_assignable(T &, const T &) &&
    hs::is_nothrow_default_constructible_v<T> && __is_standard_layout(T);
static_assert(stays_where_it_is<hs::mutex>);
static_assert(stays_where_it_is<hs::timed_mutex>);
static_assert(stays_where_it_is<hs::recursive_mutex>);
static_assert(stays_where_it_is<hs::recursive_timed_mutex>);
static_assert(stays_where_it_is<hs::once_flag>);

using lock = hs::unique_lock<hs::timed_mutex>;
static_assert(hs::is_nothrow_move_constructible_v<lock>);
static_assert(hs::is_nothrow_move_assignable_v<lock>);
static_assert(!hs::is_copy_constructible_v<lock>);
static_assert(!hs::is_copy_assignable_v<lock>);
static_assert(!hs::is_convertible_v<hs::timed_mutex &, lock>);
static_assert(!hs::is_convertible_v<lock, bool>);
static_assert(!hs::is_constructible_v<lock, hs::timed_mutex &, int>);
static_assert(hs::is_same_v<lock::mutex_type, hs::timed_mutex>);

using guard = hs::lock_guard<hs::mutex>;
static_assert(!hs::is_copy_constructible_v<guard>);
static_assert(!hs::is_convertible_v<hs::mutex &, guard>);
static_assert(hs::is_same_v<guard::mutex_type, hs::mutex>);

// Only with one mutex a scoped_lock says of which type it is.
template <class T, class = void> static constexpr bool has_type = false;
template <class T>
static constexpr bool has_type<T, hs::void_t<typename T::mutex_type>> = true;
static_assert(has_type<hs::scoped_lock<hs::mutex>>);
static_assert(!has_type<hs::scoped_lock<>>);
static_assert(!has_type<hs::scoped_lock<hs::mutex, hs::mutex>>);
static_assert(sizeof(hs::scoped_lock<hs::mutex, hs::mutex>) ==
              2 * sizeof(void *));

TEST(mutex, the_compiler_finds_the_types_by_itself) {
  hs::timed_mutex other;
  const hs::unique_lock one(global_door);
  const hs::unique_lock two(other, hs::try_to_lock);
  static_assert(hs::is_same_v<decltype(one), const hs::unique_lock<hs::mutex>>);
  static_assert(hs::is_same_v<decltype(two), const lock>);
  hs::call_once(global_flag, [] {});
  CHECK(one && two);
}
