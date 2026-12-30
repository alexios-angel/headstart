#ifndef HEADSTART_SYSTEM_WINDOWS_FOLDERS_HPP
#define HEADSTART_SYSTEM_WINDOWS_FOLDERS_HPP

#include "windows_files.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Folders of Windows, and what it knows about files.

#if defined(_WIN64) && !HEADSTART_MSVC
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::system {

int facts_of_open(file, unsigned *)
    HEADSTART_FROM_C(GetFileInformationByHandle);
int list_names(file, int what, void *to, unsigned size)
    HEADSTART_FROM_C(GetFileInformationByHandleEx);
int remove_file(wide_path) HEADSTART_FROM_C(DeleteFileW);
int remove_folder(wide_path) HEADSTART_FROM_C(RemoveDirectoryW);
int rename_name(wide_path from, wide_path to, unsigned how)
    HEADSTART_FROM_C(MoveFileExW);
int make_named(wide_path, void *) HEADSTART_FROM_C(CreateDirectoryW);
int to_narrow(unsigned to_what, unsigned how, wide_path, int size, char *to,
              int most, path, int *) HEADSTART_FROM_C(WideCharToMultiByte);

/// What Windows says about a file. Numbers of 64 bits are in two halves, and
/// for two of them the upper one comes first.
struct file_information {
  unsigned attributes, made[2], read[2], changed[2], device, size[2], links,
      number[2];
};
constexpr unsigned long long both(unsigned high, unsigned low) {
  return (static_cast<unsigned long long>(high) << 32U) + low;
}
/// Windows has no bits for who may use a file, but for one that nobody may
/// change.
constexpr unsigned mode_of(unsigned attributes, bool follow) {
  const bool is_link = (attributes & 0x400U) != 0 && !follow;
  const unsigned kind = is_link                     ? 0120000
                        : (attributes & 0x10U) != 0 ? 0040000
                                                    : 0100000;
  return kind | ((attributes & 1U) != 0 ? 0555U : 0777U);
}

/// Facts about a name, or about what it leads to if it is a link. An empty name
/// stands for the open file.
inline answer facts_of(file f, path name, bool follow, file_facts &facts) {
  const bool is_open = *name == '\0';
  const file which =
      is_open ? f : system::open_wide(name, 0, 3, follow ? 0 : 0x200000);
  file_information all{};
  const answer done = system::done_if(
      which != -1 && system::facts_of_open(which, &all.attributes) != 0);
  if (!is_open && which != -1) {
    system::close_handle(which);
  }
  // Windows counts from 1601 in steps of 100 nanoseconds.
  const auto changed =
      static_cast<long long>(system::both(all.changed[1], all.changed[0]));
  facts = {system::mode_of(all.attributes, follow),
           all.links,
           system::both(all.number[0], all.number[1]),
           all.device,
           static_cast<long long>(system::both(all.size[0], all.size[1])),
           (changed - 116444736000000000) * 100};
  return done;
}
inline answer remove_name(path name, bool is_folder) {
  const wide_name wide(name);
  auto *const remove = is_folder ? system::remove_folder : system::remove_file;
  return system::done_if(wide.is_right && remove(wide.text) != 0);
}
inline answer rename_file(path from, path to) {
  const wide_name old_name(from);
  const wide_name new_name(to);
  return system::done_if(old_name.is_right && new_name.is_right &&
                         system::rename_name(old_name.text, new_name.text, 1) !=
                             0);
}
inline answer make_folder(path name) {
  const wide_name wide(name);
  return system::done_if(wide.is_right &&
                         system::make_named(wide.text, nullptr) != 0);
}

/// A folder that is open, with some of its names.
struct folder {
  file from;
  const char *at = nullptr;
  alignas(8) char names[4096] = {};
  char name[1024] = {};
};
/// Gives the next name in a folder and says 1, or 0 at the end.
inline answer next_name(folder &in, path &name) {
  if (in.at == nullptr) {
    if (system::list_names(in.from, 10, in.names, sizeof(in.names)) == 0) {
      return system::done_if(system::last_error() == 18);
    }
    in.at = in.names;
  }
  // How far away the next one is, 14 other facts, the size of the name in
  // bytes, more facts, and the name itself.
  const auto *const facts = reinterpret_cast<const unsigned *>(in.at);
  const int size = system::to_narrow(
      65001, 0, reinterpret_cast<wide_path>(in.at + 104),
      static_cast<int>(facts[15] / 2), in.name, 1023, nullptr, nullptr);
  in.name[size] = '\0';
  name = in.name;
  in.at = facts[0] == 0 ? nullptr : in.at + facts[0];
  return 1;
}

} // namespace detail::system
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
