// Exceptions are caught by the class from which they are derived.
#include "check.hpp"

#include <headstart/exception.hpp>

#if HEADSTART_EXCEPTIONS
// Only since C++26 can a constant throw.
TEST(exception, caught_by_its_base) {
  const char *text = "";
  try {
    throw headstart::bad_exception();
  } catch (const headstart::exception &error) {
    text = error.what();
  }
  CHECK(text[0] == 'b');
}
#endif

CONSTEXPR_20_TEST(exception, what_is_virtual) {
  const headstart::bad_exception bad;
  const headstart::exception plain;
  const headstart::exception &base = bad;
  CHECK(base.what()[0] == 'b');
  CHECK(plain.what()[0] == 'e');
}
