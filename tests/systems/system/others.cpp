// Memory, clocks, random numbers and processors.
#include "check.hpp"

#include <headstart/detail/target.hpp>

#ifdef HEADSTART_KNOWS_SYSTEM
#include <cstring>
#include <ctime>

namespace sys = headstart::detail::system;

TEST(system, memory_is_full_of_zeros) {
  constexpr headstart::size_t size = 1000000;
  auto *const memory = static_cast<char *>(sys::get_pages(size));
  CHECK(memory != nullptr);
  CHECK(memory[0] == 0 && std::memcmp(memory, memory + 1, size - 1) == 0);
  std::memset(memory, 7, size);
  sys::give_pages_back(memory, size);
  CHECK(sys::get_pages(~headstart::size_t{} / 2) == nullptr);
}

TEST(system, clocks) {
  const long long seconds = sys::time_now(false) / 1000000000;
  const long long late = seconds - std::time(nullptr);
  CHECK(late >= -1 && late <= 10);
  long long before = sys::time_now(true);
  for (int i = 0; i < 1000; ++i) {
    const long long now = sys::time_now(true);
    CHECK(now >= before);
    before = now;
  }
}

TEST(system, sleep_for_sleeps_long_enough) {
  const long long begin = sys::time_now(true);
  sys::sleep_for(20000000);
  CHECK(sys::time_now(true) - begin >= 20000000);
}

TEST(system, random_bytes) {
  unsigned char first[64] = {};
  unsigned char second[64] = {};
  CHECK_EQ(sys::random_bytes(first, sizeof(first)).value, 64);
  CHECK_EQ(sys::random_bytes(second, sizeof(second)).value, 64);
  CHECK(std::memcmp(first, second, sizeof(first)) != 0);
}

TEST(system, count_processors) {
  const int count = sys::count_processors();
  CHECK(count >= 1 && count <= 8192);
}
#endif
