// What can be made of what, and what never throws.
#include <headstart/stop_token.hpp>

namespace hs = headstart;

using hs::stop_callback;
using hs::stop_source;
using hs::stop_token;

template <class T> constexpr bool is_a_value() {
  return hs::is_nothrow_copy_constructible_v<T> &&
         hs::is_nothrow_move_constructible_v<T> &&
         hs::is_nothrow_copy_assignable_v<T> &&
         hs::is_nothrow_move_assignable_v<T> &&
         hs::is_nothrow_destructible_v<T> && hs::is_nothrow_swappable_v<T>;
}
static_assert(is_a_value<stop_token>());
static_assert(is_a_value<stop_source>());
static_assert(hs::is_nothrow_default_constructible_v<stop_token>);
// It asks for memory.
static_assert(!hs::is_nothrow_default_constructible_v<stop_source>);
static_assert(hs::is_nothrow_constructible_v<stop_source, hs::nostopstate_t>);
static_assert(!hs::is_convertible_v<hs::nostopstate_t, stop_source>);

/// Whether {} is enough where a T is wanted.
template <class T> void take(T);
template <class T, class = decltype(take<T>({}))>
constexpr bool has_default(int) {
  return true;
}
template <class T> constexpr bool has_default(long) { return false; }
static_assert(!has_default<hs::nostopstate_t>(0));
static_assert(has_default<stop_token>(0));

static_assert(noexcept(hs::declval<const stop_token &>().stop_requested()));
static_assert(noexcept(hs::declval<const stop_token &>().stop_possible()));
static_assert(noexcept(hs::declval<const stop_source &>().get_token()));
static_assert(noexcept(hs::declval<stop_source &>().request_stop()));
static_assert(noexcept(hs::declval<const stop_token &>() ==
                       hs::declval<const stop_token &>()));

struct function {
  void operator()();
};
struct from_a_number {
  explicit from_a_number(int) noexcept(false);
  from_a_number(from_a_number &&) noexcept;
  void operator()() &&;
};
using callback = stop_callback<function>;
static_assert(hs::is_same_v<callback::callback_type, function>);
static_assert(hs::is_same_v<stop_token::callback_type<function>, callback>);
static_assert(!hs::is_copy_constructible_v<callback>);
static_assert(!hs::is_move_constructible_v<callback>);
static_assert(!hs::is_copy_assignable_v<callback>);
static_assert(!hs::is_move_assignable_v<callback>);
static_assert(hs::is_nothrow_constructible_v<callback, stop_token, function>);
static_assert(
    hs::is_nothrow_constructible_v<callback, const stop_token &, function>);
static_assert(!hs::is_constructible_v<callback, stop_token, int>);
static_assert(
    hs::is_constructible_v<stop_callback<from_a_number>, stop_token, int>);
static_assert(!hs::is_nothrow_constructible_v<stop_callback<from_a_number>,
                                              stop_token, int>);
static_assert(
    hs::is_same_v<decltype(stop_callback(stop_token(), function())), callback>);

/// Whether a token and a function in braces are enough.
template <class T> void take_callback(const T &);
template <class T, class = decltype(take_callback<T>(
                       {hs::declval<stop_token>(), hs::declval<function>()}))>
constexpr bool goes_unnamed(int) {
  return true;
}
template <class T> constexpr bool goes_unnamed(long) { return false; }
static_assert(!goes_unnamed<callback>(0));
