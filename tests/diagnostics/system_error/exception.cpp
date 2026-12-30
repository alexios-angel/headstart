// The exception that carries an error_code.
#include "check.hpp"

#include <headstart/system_error.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(system_error, says_what_happened) {
  const auto code = hs::make_error_code(hs::errc::bad_address);
  const hs::system_error plain(code);
  CHECK(plain.code() == code);
  CHECK(plain.what() == hs::string_view("bad address"));
  const hs::system_error with_text(code, "while reading");
  CHECK(with_text.what() == hs::string_view("while reading: bad address"));
  const hs::system_error with_string(code, hs::string("while writing"));
  CHECK(with_string.what() == hs::string_view("while writing: bad address"));
}
CONSTEXPR_20_TEST(system_error, comes_from_a_lock_without_a_string) {
  constexpr auto refused = hs::errc::operation_not_permitted;
  const hs::system_error error(hs::detail::known_error{refused});
  CHECK(error.code() == refused);
  CHECK(error.code().category() == hs::generic_category());
  CHECK(error.what() == hs::string_view("operation not permitted"));
}
CONSTEXPR_20_TEST(system_error, takes_a_number_and_a_category) {
  constexpr int number = static_cast<int>(hs::errc::io_error);
  const hs::system_error plain(number, hs::system_category());
  CHECK(plain.code() == hs::errc::io_error);
  CHECK(plain.what() == hs::string_view("input or output error"));
  const hs::system_error text(number, hs::generic_category(), "disk");
  CHECK(text.what() == hs::string_view("disk: input or output error"));
  const hs::system_error string(number, hs::generic_category(),
                                hs::string("tape"));
  CHECK(string.what() == hs::string_view("tape: input or output error"));
}
#if HEADSTART_EXCEPTIONS
TEST(system_error, is_a_runtime_error) {
  bool caught = false;
  try {
    throw hs::system_error(hs::make_error_code(hs::errc::timed_out));
  } catch (const hs::runtime_error &error) {
    caught = error.what() == hs::string_view("timed out");
  }
  CHECK(caught);
}
#endif
