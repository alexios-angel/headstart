#include "../in_arrays.hpp"

#include <headstart/string_view.hpp>

namespace hs = headstart;

CONSTEXPR_TEST(string_view, answers_as_the_second_of_an_array) {
  const hs::string_view names[] = {"", "Ada Lovelace"};
  ask_second(names);
}
CONSTEXPR_TEST(string_view, changes_as_the_second_of_an_array) {
  hs::string_view both[] = {"two", "[one]"};
  both[1].remove_prefix(1);
  both[1].remove_suffix(1);
  CHECK(both[1] == "one");
  both[1].swap(both[0]);
  CHECK(both[1] == "two");
}
