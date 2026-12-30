// What start.hpp makes memcpy() and its relatives of, beside a plain loop.
#include "check.hpp"

#include <headstart/config.hpp>

#if !HEADSTART_MSVC
#include <headstart/detail/start_blocks.hpp>

#include <cstring>
#include <string>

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

TEST(start, length) {
  CHECK_EQ(start::length(""), 0U);
  CHECK_EQ(start::length("four"), 4U);
}
#endif
