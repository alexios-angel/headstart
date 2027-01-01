// Semaphores in a constant.
#include "check.hpp"
#include "threads/times.hpp"

#include <headstart/semaphore.hpp>

namespace hs = headstart;

static_assert(hs::counting_semaphore<>::max() >= 0x7fffffff);
static_assert(hs::counting_semaphore<5>::max() >= 5);
/// Its count is as large as an address.
using large_semaphore =
    hs::counting_semaphore<static_cast<hs::ptrdiff_t>(~hs::size_t{0} >> 1)>;
static_assert(large_semaphore::max() > hs::ptrdiff_t{0x7ffffffe});
static_assert(hs::binary_semaphore::max() >= 1);
static_assert(hs::is_same_v<hs::binary_semaphore, hs::counting_semaphore<1>>);
static_assert(!__is_constructible(hs::binary_semaphore,
                                  const hs::binary_semaphore &));

template <class Semaphore> static constexpr bool takes_what_is_there() {
  Semaphore things(2);
  things.acquire();
  const bool second = things.try_acquire();
  const bool third = things.try_acquire();
  things.release();
  const bool fourth = things.try_acquire_for(check::milliseconds{1});
  const bool fifth = things.try_acquire_for(check::milliseconds{1});
  things.release(2);
  const bool sixth = things.try_acquire_until(check::clock::time_point{1});
  things.release(0);
  things.acquire();
  const bool last = things.try_acquire_until(check::clock::time_point{1});
  return second && !third && fourth && !fifth && sixth && !last;
}
CONSTEXPR_TEST(semaphore, takes_what_is_there) {
  CHECK(takes_what_is_there<hs::counting_semaphore<>>());
  CHECK(takes_what_is_there<hs::counting_semaphore<2>>());
  CHECK(takes_what_is_there<large_semaphore>());
}
CONSTEXPR_TEST(semaphore, counts_beyond_four_bytes) {
  large_semaphore many(large_semaphore::max());
  CHECK(many.try_acquire());
  many.release();
  CHECK(many.try_acquire());
}
