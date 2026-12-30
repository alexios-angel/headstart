// What can be made of threads, copied and moved.
#include "check.hpp"

#include <headstart/thread.hpp>

#include <type_traits>

namespace hs = headstart;

template <class T> constexpr bool can_only_be_moved() {
  return !std::is_copy_constructible_v<T> && !std::is_copy_assignable_v<T> &&
         std::is_nothrow_move_constructible_v<T> &&
         std::is_nothrow_move_assignable_v<T> &&
         std::is_nothrow_default_constructible_v<T>;
}
static_assert(can_only_be_moved<hs::thread>());
static_assert(can_only_be_moved<hs::jthread>());

struct job {
  void operator()() const;
};
static_assert(std::is_constructible_v<hs::thread, job>);
static_assert(std::is_constructible_v<hs::jthread, job>);
static_assert(!std::is_convertible_v<job, hs::thread>);
static_assert(!std::is_convertible_v<job, hs::jthread>);
static_assert(!std::is_constructible_v<hs::thread, const hs::thread &>);

static_assert(std::is_same_v<hs::thread::id, hs::jthread::id>);
static_assert(std::is_trivially_copyable_v<hs::thread::id>);
static_assert(sizeof(hs::thread) == sizeof(void *));

TEST(thread, writes_its_number) {
  struct stream {
    unsigned long long last = 0;
    stream &operator<<(unsigned long long number) {
      last = number;
      return *this;
    }
  } to;
  to << hs::thread::id(5);
  CHECK_EQ(to.last, 5U);
}
