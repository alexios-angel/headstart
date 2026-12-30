#ifndef HEADSTART_DETAIL_WINDOWS_ERRORS_HPP
#define HEADSTART_DETAIL_WINDOWS_ERRORS_HPP

#include "errc.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Windows has other numbers for what goes wrong than C and POSIX.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// What POSIX calls an error of Windows. All that nobody expects of a file is
/// an error of input and output.
constexpr errc error_of_windows(unsigned number) noexcept {
  constexpr struct {
    unsigned number;
    errc error;
  } known[] = {
      {2, errc::no_such_file_or_directory},
      {3, errc::no_such_file_or_directory},
      {4, errc::too_many_files_open},
      {5, errc::permission_denied},
      {6, errc::bad_file_descriptor},
      {8, errc::not_enough_memory},
      {17, errc::cross_device_link},
      {32, errc::permission_denied}, // Somebody else has it open.
      {33, errc::permission_denied}, // Somebody else has locked it.
      {39, errc::no_space_on_device},
      {80, errc::file_exists},
      {87, errc::invalid_argument},
      {112, errc::no_space_on_device},
      {122, errc::filename_too_long},         // The place for a name is full.
      {123, errc::no_such_file_or_directory}, // No file can have this name.
      {131, errc::invalid_argument}, // It is before the begin of the file.
      {145, errc::directory_not_empty},
      {183, errc::file_exists},
      {206, errc::filename_too_long},
      {232, errc::broken_pipe},
      {267, errc::not_a_directory},
      {1113, errc::illegal_byte_sequence}, // A name isn't in UTF-8.
  };
  for (const auto &one : known) {
    if (one.number == number) {
      return one.error;
    }
  }
  return errc::io_error;
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
