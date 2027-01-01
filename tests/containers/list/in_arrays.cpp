#include "../in_arrays.hpp"

#include <headstart/list.hpp>

CONSTEXPR_20_TEST(list, changes_as_the_second_of_an_array) {
  change_second_sequence<headstart::list<int>>();
}
