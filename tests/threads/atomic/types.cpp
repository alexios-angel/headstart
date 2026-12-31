// Names, sizes and other facts, beside std.
#include "check.hpp"

#include <headstart/atomic.hpp>
#include <headstart/type_traits.hpp>

#include <atomic>

namespace hs = headstart;

struct three_bytes {
  char all[3];
};

template <class T>
inline constexpr bool looks_like_std =
    sizeof(hs::atomic<T>) == sizeof(std::atomic<T>) &&
    alignof(hs::atomic<T>) == alignof(std::atomic<T>) &&
    hs::atomic<T>::is_always_lock_free == std::atomic<T>::is_always_lock_free;
static_assert(looks_like_std<bool>);
static_assert(looks_like_std<short>);
static_assert(looks_like_std<int>);
static_assert(looks_like_std<long long>);
static_assert(looks_like_std<double>);
static_assert(looks_like_std<void *>);
#ifdef __GLIBCXX__ // libc++ makes it as large as the next number
static_assert(looks_like_std<three_bytes>);
#endif

using number = hs::atomic<int>;
static_assert(hs::is_same_v<number::value_type, int>);
static_assert(hs::is_same_v<number::difference_type, int>);
static_assert(hs::is_same_v<hs::atomic<int *>::difference_type, hs::ptrdiff_t>);
static_assert(hs::is_same_v<hs::atomic_ref<float>::value_type, float>);
static_assert(hs::atomic_ref<long long>::required_alignment == 8);

static_assert(!hs::is_copy_constructible_v<number>);
static_assert(!hs::is_copy_assignable_v<number>);
static_assert(!hs::is_copy_constructible_v<hs::atomic_flag>);
static_assert(hs::is_copy_constructible_v<hs::atomic_ref<int>>);
static_assert(!hs::is_copy_assignable_v<hs::atomic_ref<int>>);
static_assert(hs::is_trivially_destructible_v<number>);
static_assert(hs::is_nothrow_constructible_v<number, int>);

static_assert(hs::is_same_v<hs::atomic_bool, hs::atomic<bool>>);
static_assert(hs::is_same_v<hs::atomic_uint, hs::atomic<unsigned>>);
static_assert(hs::is_same_v<hs::atomic_size_t, hs::atomic<hs::size_t>>);
static_assert(hs::atomic_signed_lock_free::is_always_lock_free);

// The numbers of the orders are those of std.
static_assert(static_cast<int>(hs::memory_order_relaxed) ==
              static_cast<int>(std::memory_order_relaxed));
static_assert(static_cast<int>(hs::memory_order_acq_rel) ==
              static_cast<int>(std::memory_order_acq_rel));
static_assert(static_cast<int>(hs::memory_order_seq_cst) ==
              static_cast<int>(std::memory_order_seq_cst));

// A variable needs no code when the program begins.
static hs::atomic<int> in_a_static_variable{3};

TEST(atomic, in_a_static_variable) {
  CHECK_EQ(in_a_static_variable.exchange(4), 3);
}
