// Shared libraries that hide their names still know each other's things.
#include "check.hpp"

#ifndef _WIN32
#include "support/shared_libraries/libraries.hpp"

TEST(shared_libraries, know_the_type_of_an_any) {
  CHECK_EQ(second::number_in(first::keep(5)), 5);
  CHECK_EQ(second::number_in(headstart::any(6)), 6);
  CHECK_EQ(second::number_in(headstart::any(6L)), -1);
}
TEST(shared_libraries, know_the_type_of_a_function) {
  CHECK(second::knows(first::add_one()));
  CHECK_EQ(first::add_one()(2), 3);
}
TEST(shared_libraries, know_the_deleter_of_a_shared_ptr) {
  const auto five = first::share(5);
  CHECK(second::knows(five) && *five == 5);
}
TEST(shared_libraries, catch_each_others_exceptions) {
  for (int how = 0; how <= 4; ++how) {
    CHECK_EQ(second::catches(first::fail, how), how);
  }
}
#endif
