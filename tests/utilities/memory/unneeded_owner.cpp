// A new object that compare_exchange doesn't need ends outside of the lock.
// This is a file of its own because GCC 16 takes an owner of another class for
// one of this class, and then warns of the memory behind it.
#include "check.hpp"

#include <headstart/memory.hpp>

namespace {

/// Only remembers whether it is locked.
struct watched_lock {
  bool &locked;
  template <class Act>
  HEADSTART_CONSTEXPR20 void operator()(const Act &act) const {
    locked = true;
    act();
    locked = false;
  }
};
struct guest {
  HEADSTART_CONSTEXPR20 guest(const bool &lock, bool &answer)
      : locked(lock), ended_inside(answer) {}
  guest(const guest &) = delete;
  guest &operator=(const guest &) = delete;
  HEADSTART_CONSTEXPR20 ~guest() { ended_inside = ended_inside || locked; }
  const bool &locked;
  bool &ended_inside;
};
HEADSTART_CONSTEXPR20 bool ends_inside(bool fits) {
  bool locked = false;
  bool inside = false;
  {
    auto place = headstart::make_shared<guest>(locked, inside);
    headstart::shared_ptr<guest> expected;
    if (fits) {
      expected = place;
    }
    auto next = headstart::make_shared<guest>(locked, inside);
    CHECK_EQ(headstart::detail::compare_exchange_owner(place, expected, next,
                                                       watched_lock{locked}),
             fits);
  }
  return inside;
}

} // namespace

CONSTEXPR_20_TEST(memory, unneeded_object_ends_outside_of_the_lock) {
  CHECK(!ends_inside(true));
  CHECK(!ends_inside(false));
}
