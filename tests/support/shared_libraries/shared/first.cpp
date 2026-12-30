// The library that makes things.
#include "support/shared_libraries/libraries.hpp"

#include <headstart/optional.hpp>
#include <headstart/stdexcept.hpp>

namespace hs = headstart;

hs::any first::keep(int number) { return number; }
hs::function<int(int)> first::add_one() { return plus{1}; }
void first::fail([[maybe_unused]] int how) {
#if HEADSTART_EXCEPTIONS
  if (how == 1) {
    throw hs::out_of_range("behind the end");
  }
  if (how == 2) {
    static_cast<void>(hs::optional<int>().value());
  }
  if (how == 3) {
    static_cast<void>(hs::function<void()>()());
  }
#endif
}
