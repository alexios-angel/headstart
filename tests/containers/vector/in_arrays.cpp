#include "../in_arrays.hpp"

#include <headstart/vector.hpp>

CONSTEXPR_20_TEST(vector, changes_as_the_second_of_an_array) {
  change_second_sequence<headstart::vector<int>>();
}
