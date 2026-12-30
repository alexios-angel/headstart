// Files and folders, for which each processor has numbers of its own.
#include "alone.hpp"

namespace {

namespace sys = alone::sys;
constexpr const char *folder = "headstart_folder";
constexpr const char *first = "headstart_folder/first";
constexpr const char *second = "headstart_folder/second";
constexpr const char *third = "headstart_folder/third";

/// The number of an open file, or -1.
sys::file open(const char *name, sys::purpose what, sys::opened how) {
  return static_cast<sys::file>(sys::open_file(name, what, how).value);
}
void write_new_file(const char *name, const char *text) {
  const sys::file file = open(name, sys::to_write, sys::as_new);
  CHECK(file >= 0);
  CHECK(sys::write_some(file, text, strlen(text)).value ==
        static_cast<long long>(strlen(text)));
  CHECK(!sys::close_file(file).failed());
}
/// How long a file is, or -1 if there is none.
long long size_of(const char *name) {
  sys::file_facts facts{};
  return sys::facts_of(sys::here, name, true, facts).failed() ? -1 : facts.size;
}
/// How many names are in the folder. Some systems also have "." and ".." there.
int count_names() {
  sys::folder names{open(folder, sys::to_read, sys::as_it_was)};
  int count = 0;
  sys::path name = nullptr;
  while (sys::next_name(names, name).value == 1) {
    count += *name == '.' ? 0 : 1;
  }
  sys::close_file(names.from);
  return count;
}

} // namespace

int main() {
  CHECK(!sys::make_folder(folder).failed());
  write_new_file(first, "five\n");
  write_new_file(second, "");
  CHECK(size_of(first) == 5 && size_of(second) == 0 && size_of(third) == -1);
  CHECK(count_names() == 2);
  CHECK(!sys::rename_file(first, third).failed());
  CHECK(size_of(third) == 5 && size_of(first) == -1);
  CHECK(!sys::remove_name(second, false).failed());
  CHECK(count_names() == 1);
  // Linux can't read memory that the program has given back.
  void *const gone = sys::get_pages(1);
  sys::give_pages_back(gone, 1);
  const sys::file file = open(third, sys::to_write, sys::at_its_end);
  CHECK(sys::write_some(file, gone, 1).failed());
  sys::close_file(file);
  sys::remove_name(third, false);
  CHECK(!sys::remove_name(folder, true).failed());
  CHECK(size_of(folder) == -1);
  return alone::wrong;
}
