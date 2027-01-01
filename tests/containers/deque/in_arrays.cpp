#include "../in_arrays.hpp"

#include <headstart/deque.hpp>

CONSTEXPR_20_TEST(deque, changes_as_the_second_of_an_array) {
  change_second_sequence<headstart::deque<int>>();
}
