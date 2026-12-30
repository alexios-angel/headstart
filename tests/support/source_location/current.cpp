#include "check.hpp"

#include <headstart/source_location.hpp>

namespace hs = headstart;

namespace {

constexpr bool same(const char *a, const char *b) {
  while (*a != 0 && *a == *b) {
    ++a;
    ++b;
  }
  return *a == *b;
}

/// The place of whoever calls this.
constexpr hs::source_location
here(hs::source_location place = hs::source_location::current()) {
  return place;
}

constexpr hs::source_location nowhere;

} // namespace

CONSTEXPR_TEST(source_location, current) {
  CHECK(here().line() == __LINE__);
  CHECK(same(here().file_name(), __FILE__));
  CHECK(nowhere.line() == 0 && nowhere.column() == 0);
  CHECK(same(nowhere.file_name(), "") && same(nowhere.function_name(), ""));
}

// Only when it runs, because __func__ isn't in all constants.
static const char *this_name() { return __func__; }
static hs::source_location this_place() {
  return hs::source_location::current();
}
TEST(source_location, names_the_function) {
  CHECK(this_place().function_name()[0] != 0);
  CHECK(same(this_name(), "this_name"));
}
