// The header can be read in C++17, where it has nothing.
#include "check.hpp"

#include <headstart/ranges.hpp>

CONSTEXPR_TEST(ranges, the_header_is_empty_in_cpp17) {
#if HEADSTART_CONCEPTS
  CHECK(headstart::ranges::view<headstart::ranges::subrange<int *>>);
#endif
}
