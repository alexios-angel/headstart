// Where the thread-local variables of a program are, for invented programs.
#include "check.hpp"

#include <headstart/detail/target.hpp>

#ifdef HEADSTART_ENTRY
#include <headstart/detail/start_threads.hpp>

#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace start = headstart::detail::start;
using headstart::size_t;

namespace {

/// The headers of a program, as elf(5) shows them for 64 and for 32 bits.
struct header {
#if __SIZEOF_POINTER__ == 8
  unsigned kind, flags;
#else
  unsigned kind;
#endif
  size_t offset, address, physical, filled, size;
#if __SIZEOF_POINTER__ == 4
  unsigned flags;
#endif
  size_t alignment;
};
constexpr unsigned headers_themselves = 6;
constexpr unsigned thread_local_variables = 7;

/// Makes the variables of a program where they begin with "begin" and have so
/// many bytes, and says whether they are where they have to be.
void check_image(size_t address, size_t size, size_t alignment) {
  header headers[3] = {};
  const char bytes[] = "begin";
  const size_t moved = reinterpret_cast<size_t>(bytes) - address;
  headers[0].kind = headers_themselves;
  headers[0].address = reinterpret_cast<size_t>(headers) - moved;
  headers[1].kind = thread_local_variables;
  headers[1].address = address;
  headers[1].filled = 5;
  headers[1].size = size;
  headers[1].alignment = alignment;
  start::thread_image image;
  image.find(reinterpret_cast<const char *>(headers), sizeof(header), 3);

  void *const memory = std::calloc(1, image.size() + 1);
  auto *const pointer = static_cast<char *>(image.make(memory, 1234));
  // What a linker says about the first variable.
  const size_t gap = headstart::detail::arch::thread_gap;
  const bool below = headstart::detail::arch::thread_gap < 0;
  const size_t distance =
      below ? 0 - ((size + address + alignment - 1) / alignment * alignment -
                   address)
            : gap + ((address - gap) % alignment);
  const char *const variables =
      pointer + static_cast<headstart::ptrdiff_t>(distance);
  CHECK(std::memcmp(variables, bytes, 5) == 0);
  CHECK_EQ(reinterpret_cast<size_t>(variables) % alignment,
           address % alignment);
  CHECK(variables >= memory);
  CHECK(variables + size <= static_cast<char *>(memory) + image.size());
  if (below) {
    CHECK_EQ(reinterpret_cast<size_t *>(pointer)[0],
             reinterpret_cast<size_t>(pointer));
    CHECK_EQ(reinterpret_cast<size_t *>(pointer)[5], 1234U);
    CHECK(pointer + 64 <= static_cast<char *>(memory) + image.size());
  }
  std::free(memory);
}

} // namespace

TEST(start, thread_local_variables) {
  for (const size_t alignment : {1, 4, 16, 64, 256, 4096}) {
    for (const size_t address : {0x10000, 0x10010, 0x10ff0}) {
      check_image(address, 5, alignment);
      check_image(address, 100, alignment);
      check_image(address, 5000, alignment);
    }
  }
}

TEST(start, a_program_without_thread_local_variables) {
  start::thread_image image;
  image.find(nullptr, sizeof(header), 0);
  void *const memory = std::calloc(1, image.size());
  auto *const pointer = static_cast<char *>(image.make(memory, 1));
  CHECK(pointer >= memory);
  CHECK(pointer + 48 <= static_cast<char *>(memory) + image.size());
  std::free(memory);
}
#endif
