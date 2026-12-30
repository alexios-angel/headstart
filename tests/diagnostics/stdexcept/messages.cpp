// Messages are copied, and copies share them.
#include "check.hpp"

#include <headstart/stdexcept.hpp>

#include <string>

namespace hs = headstart;

constexpr bool same(const char *a, const char *b) {
  while (*a != '\0' && *a == *b) {
    ++a;
    ++b;
  }
  return *a == *b;
}

CONSTEXPR_20_TEST(stdexcept, keeps_a_copy_of_the_message) {
  char text[] = "too long";
  hs::length_error error(text);
  text[0] = 'x';
  CHECK(same(error.what(), "too long"));
  const hs::length_error copy = error;
  error = hs::length_error("other");
  CHECK(same(copy.what(), "too long"));
  CHECK(same(error.what(), "other"));
  const hs::logic_error &base = error;
  CHECK(same(base.what(), "other"));
}

// std::string is a constant only with newer libraries.
TEST(stdexcept, takes_a_string) {
  const std::string text = "bad number";
  CHECK(same(hs::invalid_argument(text).what(), "bad number"));
  CHECK(same(hs::range_error(text).what(), "bad number"));
}
