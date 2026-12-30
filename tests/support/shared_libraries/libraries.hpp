#ifndef HEADSTART_TESTS_SUPPORT_SHARED_LIBRARIES_HPP
#define HEADSTART_TESTS_SUPPORT_SHARED_LIBRARIES_HPP

/// \file
/// What two shared libraries give to the program and to each other. They hide
/// all of their other names, as most libraries do.

#include <headstart/any.hpp>
#include <headstart/functional.hpp>
#include <headstart/memory.hpp>

namespace first {
HEADSTART_ONE_PER_PROGRAM headstart::any keep(int number);
HEADSTART_ONE_PER_PROGRAM headstart::function<int(int)> add_one();
HEADSTART_ONE_PER_PROGRAM headstart::shared_ptr<int> share(int number);
HEADSTART_ONE_PER_PROGRAM void fail(int how);
} // namespace first

/// They say what they find in the things of the first library.
namespace second {
HEADSTART_ONE_PER_PROGRAM int number_in(const headstart::any &kept);
HEADSTART_ONE_PER_PROGRAM bool knows(const headstart::function<int(int)> &f);
HEADSTART_ONE_PER_PROGRAM bool knows(const headstart::shared_ptr<int> &p);
HEADSTART_ONE_PER_PROGRAM int catches(void (*act)(int), int how);
} // namespace second

/// A function object that both libraries know. Without the macro each of them
/// would have a type of its own.
struct HEADSTART_ONE_PER_PROGRAM plus {
  int more;
  constexpr int operator()(int x) const { return x + more; }
  void operator()(const int *object) const { delete object; }
};

#endif
