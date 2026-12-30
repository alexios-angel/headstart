#ifndef HEADSTART_SYSTEM_WINDOWS_FILES_HPP
#define HEADSTART_SYSTEM_WINDOWS_FILES_HPP

#include "../detail/c_library.hpp"
#include "../detail/system_types.hpp"
#include "../detail/windows_errors.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Files of Windows. Its handles are numbers here, and a name is in UTF-8 until
/// Windows gets it.

#if defined(_WIN64) && !HEADSTART_MSVC
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::system {

using file = long long;
using wide_path = const wchar_t *; // in UTF-16
unsigned last_error() HEADSTART_FROM_C(GetLastError);
file standard_handle(int) HEADSTART_FROM_C(GetStdHandle);
file open_named(wide_path, unsigned rights, unsigned others, void *,
                unsigned way, unsigned flags, file)
    HEADSTART_FROM_C(CreateFileW);
int close_handle(file) HEADSTART_FROM_C(CloseHandle);
int read_part(file, void *to, unsigned size, unsigned *done, void *)
    HEADSTART_FROM_C(ReadFile);
int write_part(file, const void *from, unsigned size, unsigned *done, void *)
    HEADSTART_FROM_C(WriteFile);
int seek(file, long long place, long long *now, int from)
    HEADSTART_FROM_C(SetFilePointerEx);
int to_wide(unsigned from, unsigned how, path, int size, wchar_t *to, int most)
    HEADSTART_FROM_C(MultiByteToWideChar);

/// What a call has given, or the error of one that has failed.
inline answer done_if(bool good, long long given = 0) {
  return good ? given
              : -static_cast<int>(
                    detail::error_of_windows(system::last_error()));
}

/// A name as Windows wants it. Without a special form it doesn't take more than
/// 260 characters, so there is more than enough room.
struct wide_name {
  explicit wide_name(path name)
      : is_right(system::to_wide(65001, 8, name, -1, text, 1024) != 0) {}
  wchar_t text[1024];
  bool is_right;
};
/// Opens a file or a folder, or gives -1. As on Unix, others may do anything
/// with it meanwhile.
inline file open_wide(path name, unsigned rights, unsigned way,
                      unsigned flags) {
  const wide_name wide(name);
  return wide.is_right ? system::open_named(wide.text, rights, 7, nullptr, way,
                                            flags | 0x2000000, 0)
                       : -1;
}

inline constexpr file here = -2; // the folder in which the program runs
/// 0 for the standard input, 1 for the output and 2 for errors.
inline file standard_file(int number) {
  return system::standard_handle(-10 - number);
}

inline answer open_file(path name, purpose what, opened how) {
  // To write is one right, and to write only at the end is another.
  const unsigned writes = how == at_its_end ? 4 : 0x40000000;
  const unsigned rights =
      (what == to_write ? 0 : 0x80000000) | (what == to_read ? 0 : writes);
  constexpr unsigned ways[] = {3, 2, 4, 1};
  const file made = system::open_wide(name, rights, ways[how], 0x80);
  return system::done_if(made != -1, made);
}
inline answer close_file(file f) {
  return system::done_if(system::close_handle(f) != 0);
}
/// One call may not have more than 4 GiB.
constexpr unsigned part_of(size_t size) {
  return static_cast<unsigned>(size < 0x7fffffff ? size : 0x7fffffff);
}
inline answer read_some(file from, void *to, size_t size) {
  unsigned done = 0;
  const bool good =
      system::read_part(from, to, system::part_of(size), &done, nullptr) != 0;
  // A pipe is at its end when nobody can write into it any more.
  return system::done_if(good || system::last_error() == 109, done);
}
inline answer write_some(file to, const void *from, size_t size) {
  unsigned done = 0;
  const bool good =
      system::write_part(to, from, system::part_of(size), &done, nullptr) != 0;
  return system::done_if(good, done);
}
/// Goes to a place in a file, counted from its begin (0), from the place now
/// (1) or from its end (2), and says where that is.
inline answer move_to(file f, long long place, int from) {
  long long now = 0;
  const bool good = system::seek(f, place, &now, from) != 0;
  return system::done_if(good, now);
}

} // namespace detail::system
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
