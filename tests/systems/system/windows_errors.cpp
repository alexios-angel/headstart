// The table of Windows' errors is the same on every system.
#include "check.hpp"

#include <headstart/detail/windows_errors.hpp>

using headstart::errc;
using headstart::detail::error_of_windows;

CONSTEXPR_TEST(system, errors_of_windows_have_names_of_posix) {
  CHECK(error_of_windows(2) == errc::no_such_file_or_directory);
  CHECK(error_of_windows(5) == errc::permission_denied);
  CHECK(error_of_windows(80) == errc::file_exists);
  CHECK(error_of_windows(1113) == errc::illegal_byte_sequence);
}

CONSTEXPR_TEST(system, an_unknown_error_of_windows_is_one_of_input_and_output) {
  CHECK(error_of_windows(0) == errc::io_error);
  CHECK(error_of_windows(12345) == errc::io_error);
}
