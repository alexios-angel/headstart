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

template <class Error, class Text>
HEADSTART_CONSTEXPR20 bool says(const Text &text) {
  const Error error(text);
  const Error copy = error;
  const hs::exception &base = copy;
  return same(base.what(), "bad number");
}
namespace {
/// A string as others write one: it has c_str().
struct own_string {
  const char *text;
  [[nodiscard]] constexpr const char *c_str() const { return text; }
};
} // namespace
CONSTEXPR_20_TEST(stdexcept, all_classes_keep_the_message) {
  CHECK(says<hs::logic_error>("bad number"));
  CHECK(says<hs::domain_error>("bad number"));
  CHECK(says<hs::invalid_argument>("bad number"));
  CHECK(says<hs::length_error>("bad number"));
  CHECK(says<hs::out_of_range>("bad number"));
  CHECK(says<hs::runtime_error>("bad number"));
  CHECK(says<hs::range_error>("bad number"));
  CHECK(says<hs::overflow_error>("bad number"));
  CHECK(says<hs::underflow_error>("bad number"));
  CHECK(says<hs::logic_error>(own_string{"bad number"}));
  CHECK(says<hs::runtime_error>(own_string{"bad number"}));
}
