#ifndef HEADSTART_SYSTEM_MACOS_FILES_HPP
#define HEADSTART_SYSTEM_MACOS_FILES_HPP

#include "../detail/c_library.hpp"
#include "../detail/processor.hpp"
#include "../detail/system_types.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Files and folders of macOS. Only macos.hpp includes this.

#ifdef __APPLE__
namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::system {

int *error_number() HEADSTART_FROM_C(__error);
int open_named(path, int how, ...) HEADSTART_FROM_C(open);
int close_number(int) HEADSTART_FROM_C(close);
long read_part(int from, void *to, size_t) HEADSTART_FROM_C(read);
long write_part(int to, const void *from, size_t) HEADSTART_FROM_C(write);
long long seek(int, long long place, int from) HEADSTART_FROM_C(lseek);
int remove_file(path) HEADSTART_FROM_C(unlink);
int remove_folder(path) HEADSTART_FROM_C(rmdir);
int rename_name(path from, path to) HEADSTART_FROM_C(rename);
int make_named(path, int mode) HEADSTART_FROM_C(mkdir);
int list_names(int, const unsigned *what, void *to, size_t, unsigned long long)
    HEADSTART_FROM_C(getattrlistbulk);

/// What <sys/stat.h> has for facts about a file. The times are in seconds and
/// nanoseconds: when it was read, changed, had its facts changed, and was made.
struct stat_facts {
  int device;
  unsigned short mode, links;
  unsigned long long number;
  unsigned owner, group, special;
  long times[8];
  long long size, blocks;
  int more[8];
};
// On x86-64 the names without an ending are for files with numbers of 32 bits.
#ifdef __x86_64__
int facts_of_open(int, stat_facts *) __asm__("_fstat$INODE64");
int facts_of_named(int, path, stat_facts *, int) __asm__("_fstatat$INODE64");
#else
int facts_of_open(int, stat_facts *) HEADSTART_FROM_C(fstat);
int facts_of_named(int, path, stat_facts *, int how) HEADSTART_FROM_C(fstatat);
#endif

/// Calls a function of the library, and again if a signal has come in between.
template <class Function, class... Args>
answer ask(Function *function, Args... args) {
  long long done = function(args...);
  while (done < 0 && *system::error_number() == 4) {
    done = function(args...);
  }
  return done < 0 ? -*system::error_number() : done;
}
/// One call may not have more than 2 GiB.
constexpr size_t part_of(size_t size) {
  return size < 0x7fffffff ? size : 0x7fffffff;
}

using file = int;
inline constexpr file here = -2; // the folder in which the program runs
/// 0 for the standard input, 1 for the output and 2 for errors.
inline file standard_file(int number) { return number; }

inline answer open_file(path name, purpose what, opened how) {
  constexpr unsigned flags[] = {0x1000000, 0x1000600, 0x1000208, 0x1000a00};
  return system::ask(system::open_named, name,
                     static_cast<int>(what | flags[how]), 0666);
}
// It isn't asked again: the number may already belong to another file.
inline answer close_file(file f) {
  return system::close_number(f) < 0 ? -*system::error_number() : 0;
}
inline answer read_some(file from, void *to, size_t size) {
  return system::ask(system::read_part, from, to, system::part_of(size));
}
inline answer write_some(file to, const void *from, size_t size) {
  return system::ask(system::write_part, to, from, system::part_of(size));
}
/// Goes to a place in a file, counted from its begin (0), from the place now
/// (1) or from its end (2), and says where that is.
inline answer move_to(file f, long long place, int from) {
  return system::ask(system::seek, f, place, from);
}

/// Facts about a name, or about what it leads to if it is a link. An empty name
/// stands for the open file.
inline answer facts_of(file f, path name, bool follow, file_facts &facts) {
  stat_facts all{};
  const answer done = *name == '\0'
                          ? system::ask(system::facts_of_open, f, &all)
                          : system::ask(system::facts_of_named, f, name, &all,
                                        follow ? 0 : 0x20);
  facts = {all.mode,   all.links, all.number,
           all.device, all.size,  (all.times[2] * 1000000000) + all.times[3]};
  return done;
}
inline answer remove_name(path name, bool is_folder) {
  return system::ask(is_folder ? system::remove_folder : system::remove_file,
                     name);
}
inline answer rename_file(path from, path to) {
  return system::ask(system::rename_name, from, to);
}
inline answer make_folder(path name) {
  return system::ask(system::make_named, name, 0777);
}

/// A folder that is open, with some of its names.
struct folder {
  file from;
  long long left = 0;
  const char *at = nullptr;
  alignas(8) char names[2024] = {};
};
/// Gives the next name in a folder and says 1, or 0 at the end.
inline answer next_name(folder &in, path &name) {
  if (in.left == 0) {
    // Of five groups of facts: a list of those that are there, and the name.
    constexpr unsigned wanted[] = {5, 0x80000001, 0, 0, 0, 0};
    const answer found = system::ask(system::list_names, in.from, wanted,
                                     in.names, sizeof(in.names), 0ULL);
    if (found.value <= 0) {
      return found;
    }
    in.left = found.value;
    in.at = in.names;
  }
  // First the size of all, then five numbers, and then how far the name is.
  const int *const facts = reinterpret_cast<const int *>(in.at);
  name = in.at + 24 + facts[6];
  in.at += facts[0];
  --in.left;
  return 1;
}

} // namespace detail::system
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
