// Files and folders. There is nothing constexpr about them.
#include "check.hpp"

#include <headstart/detail/target.hpp>

#ifdef HEADSTART_KNOWS_SYSTEM
#include <cstdlib>
#include <string>

namespace sys = headstart::detail::system;

namespace {

/// A new folder for one test, which is gone after it.
struct empty_folder {
  empty_folder() {
    const char *place = std::getenv("TMPDIR");
    const auto now = std::to_string(sys::time_now(true));
    name = std::string(place != nullptr ? place : "/tmp") + "/headstart-" + now;
    CHECK(!sys::make_folder(name.c_str()).failed());
  }
  ~empty_folder() { CHECK(!sys::remove_name(name.c_str(), true).failed()); }
  std::string name;
};

sys::file number(sys::answer opened) {
  CHECK(!opened.failed());
  return static_cast<sys::file>(opened.value);
}
int error(sys::answer done) { return static_cast<int>(done.error()); }

} // namespace

TEST(system, a_file_is_written_and_read) {
  const empty_folder in;
  const std::string name = in.name + "/numbers";
  const auto file =
      number(sys::open_file(name.c_str(), sys::to_change, sys::as_new));
  CHECK_EQ(sys::write_some(file, "0123456789", 10).value, 10);
  CHECK_EQ(sys::move_to(file, -3, 2).value, 7);
  char text[8] = {};
  CHECK_EQ(sys::read_some(file, text, 8).value, 3);
  CHECK_EQ(std::string(text), "789");
  CHECK_EQ(sys::move_to(file, 5, 0).value, 5);
  CHECK_EQ(sys::move_to(file, 2, 1).value, 7);
  CHECK_EQ(sys::move_to(file, 5000000000, 0).value, 5000000000);
  CHECK(!sys::close_file(file).failed());
  CHECK_EQ(error(sys::close_file(file)), 9); // it isn't open
  CHECK(!sys::remove_name(name.c_str(), false).failed());
}

TEST(system, a_file_is_opened_in_each_way) {
  const empty_folder in;
  const std::string text = in.name + "/text";
  const char *name = text.c_str();
  CHECK_EQ(error(sys::open_file(name, sys::to_read, sys::as_it_was)), 2);
  auto file = number(sys::open_file(name, sys::to_write, sys::as_empty));
  sys::write_some(file, "one", 3);
  sys::close_file(file);
  CHECK_EQ(error(sys::open_file(name, sys::to_write, sys::as_new)), 17);
  file = number(sys::open_file(name, sys::to_write, sys::at_its_end));
  sys::write_some(file, "two", 3);
  CHECK_EQ(sys::move_to(file, 0, 1).value, 6);
  sys::close_file(file);
  file = number(sys::open_file(name, sys::to_write, sys::as_empty));
  CHECK_EQ(sys::move_to(file, 0, 2).value, 0);
  sys::close_file(file);
  sys::remove_name(name, false);
}

TEST(system, facts_about_files) {
  const empty_folder in;
  const std::string old_name = in.name + "/a";
  const std::string name = in.name + "/b";
  const auto file =
      number(sys::open_file(old_name.c_str(), sys::to_write, sys::as_new));
  sys::write_some(file, "text", 4);
  sys::file_facts open{};
  CHECK(!sys::facts_of(file, "", true, open).failed());
  CHECK_EQ(open.mode & 0170000U, 0100000U); // a file like any other
  CHECK_EQ(open.links, 1U);
  CHECK_EQ(open.size, 4);
  const long long age = sys::time_now(false) - open.changed;
  CHECK(age > -60000000000 && age < 60000000000);
  sys::close_file(file);

  CHECK(!sys::rename_file(old_name.c_str(), name.c_str()).failed());
  sys::file_facts named{};
  CHECK(!sys::facts_of(sys::here, name.c_str(), true, named).failed());
  CHECK(named.number == open.number && named.device == open.device);
  CHECK_EQ(error(sys::facts_of(sys::here, old_name.c_str(), true, named)), 2);
  CHECK(!sys::facts_of(sys::here, in.name.c_str(), true, named).failed());
  CHECK_EQ(named.mode & 0170000U, 0040000U); // a folder
  sys::remove_name(name.c_str(), false);
}

TEST(system, names_in_a_folder) {
  const empty_folder in;
  // More than fit into the memory of a `folder`.
  for (int i = 0; i < 200; ++i) {
    const std::string name = in.name + "/" + std::to_string(i);
    sys::close_file(
        number(sys::open_file(name.c_str(), sys::to_write, sys::as_new)));
  }
  sys::folder names{
      number(sys::open_file(in.name.c_str(), sys::to_read, sys::as_it_was))};
  int count = 0;
  int sum = 0;
  sys::path name = nullptr;
  while (sys::next_name(names, name).value == 1) {
    count += *name == '.' ? 0 : 1; // Not all systems have "." and ".." there.
    sum += std::atoi(name);
  }
  sys::close_file(names.from);
  CHECK_EQ(count, 200);
  CHECK_EQ(sum, 199 * 200 / 2);
  CHECK_EQ(error(sys::next_name(names, name)), 9);
  for (int i = 0; i < 200; ++i) {
    sys::remove_name((in.name + "/" + std::to_string(i)).c_str(), false);
  }
}
#endif
