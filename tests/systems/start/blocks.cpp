// What start.hpp makes memcpy() and its relatives of, beside a plain loop.
#include "check.hpp"

#include <headstart/config.hpp>

#if !HEADSTART_MSVC
#include <headstart/detail/start_blocks.hpp>

#include <cstring>
#include <string>
#ifdef __linux__
#include <sys/mman.h>
#endif

namespace start = headstart::detail::start;

namespace {

constexpr int sizes = 100;

/// 200 bytes that are all different from their neighbours.
std::string some_bytes() {
  std::string bytes(200, '\0');
  for (int i = 0; i < 200; ++i) {
    bytes[i] = static_cast<char>(i * 7 + 1);
  }
  return bytes;
}

} // namespace

TEST(start, copy_works_when_the_places_overlap) {
  const std::string before = some_bytes();
  for (int size = 0; size < sizes; ++size) {
    for (int to = 0; to < 70; to += 3) {
      std::string bytes = before;
      start::copy(&bytes[to], &bytes[35], size);
      std::string right = before;
      right.replace(to, size, before, 35, size);
      CHECK(bytes == right);
    }
  }
}

TEST(start, fill) {
  const std::string before = some_bytes();
  for (int size = 0; size < sizes; ++size) {
    for (int to = 0; to < 20; ++to) {
      std::string bytes = before;
      start::fill(&bytes[to], 0xab, size);
      std::string right = before;
      right.replace(to, size, size, '\xab');
      CHECK(bytes == right);
    }
  }
}

TEST(start, compare_looks_at_the_first_difference) {
  for (int size = 1; size < sizes; ++size) {
    for (int at = 0; at < size; ++at) {
      std::string a(size + 2, '\xc8');
      std::string b(size + 1, '\xc8');
      CHECK_EQ(start::compare(&a[1], b.data(), size), 0);
      b[at] = 'd'; // less, and more than a negative char
      b[at + 1] = '\xff';
      CHECK(start::compare(&a[1], b.data(), size) > 0);
      CHECK(start::compare(b.data(), &a[1], size) < 0);
    }
  }
}

TEST(start, find_gives_the_first_one) {
  const std::string bytes = some_bytes();
  for (int from = 0; from < 20; ++from) {
    for (int at = from; at < 100; ++at) {
      std::string text(200, 'a');
      text[at] = '\xe1'; // 'a' with its highest bit
      text[at + 1] = '\xe1';
      CHECK(start::find(&text[from], 0xe1, 200 - from) == &text[at]);
      CHECK(start::find(&text[from], 0xe1, at - from) == nullptr);
      CHECK(start::find(&bytes[from], static_cast<unsigned char>(bytes[at]),
                        200 - from) == &bytes[at]);
    }
  }
}

#ifdef __linux__
// Behind the byte that is looked for there is a page that nobody may read.
TEST(start, find_reads_nothing_behind_the_byte) {
  constexpr int page = 65536;
  auto *const pages =
      static_cast<char *>(mmap(nullptr, 2 * page, PROT_READ | PROT_WRITE,
                               MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
  mprotect(pages + page, page, PROT_NONE);
  pages[page - 1] = 'x';
  for (int size = 1; size < 40; ++size) {
    const char *const from = pages + page - size;
    CHECK(start::find(from, 'x', 1000) == pages + page - 1);
  }
  munmap(pages, 2 * page);
}
#endif

TEST(start, length) {
  CHECK_EQ(start::length(""), 0U);
  CHECK_EQ(start::length("four"), 4U);
}
#endif
