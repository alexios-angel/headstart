// With HEADSTART_CHECKS=1 an atomic_ref to an object at the wrong address ends
// the program. Some processors would do so themselves, others only sometimes
// read half of a new value.
// needs: googlemock
#define HEADSTART_CHECKS 1
#define HEADSTART_ABORT(text) (std::fputs(text, stderr), std::_Exit(1))
#include "check.hpp"

#include <cstdio>
#include <cstdlib>

#include <headstart/atomic.hpp>

namespace {
struct two_numbers {
  int first;
  int second;
};
} // namespace
using reference = headstart::atomic_ref<two_numbers>;

static int first_at(two_numbers *place) {
  return reference(*place).load().first;
}

// This ends a process of its own.
TEST(checked_alignment, an_object_between_two_places_ends_the_program) {
  if constexpr (reference::required_alignment != alignof(two_numbers)) {
    alignas(reference::required_alignment) int numbers[] = {1, 2, 3, 4};
    CHECK_EQ(first_at(reinterpret_cast<two_numbers *>(numbers)), 1);
    EXPECT_DEATH(first_at(reinterpret_cast<two_numbers *>(numbers + 1)),
                 "isn't aligned");
  }
}
