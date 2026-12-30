// terminate() calls the handler that std knows.
// needs: googlemock
#include "check.hpp"

#include <headstart/exception.hpp>

#include <cstdio>
#include <cstdlib>
#include <exception>

// It ends the program, so it has a process of its own.
TEST(exception, terminate_calls_the_handler) {
  EXPECT_DEATH(
      {
        std::set_terminate([] {
          std::fputs("the handler", stderr);
          std::_Exit(1);
        });
        headstart::terminate();
      },
      "the handler");
}
