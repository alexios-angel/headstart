// copy_if, remove_copy, remove_copy_if, replace_copy, replace_copy_if,
// reverse_copy and rotate_copy.
#include "../kinds.hpp"

#include <headstart/algorithm.hpp>

namespace hs = headstart;
using kinds::level;
using kinds::place;

namespace {
constexpr auto is_even = [](int x) { return kinds::answer{x % 2 == 0}; };
} // namespace

CONSTEXPR_TEST(algorithm, copies_only_some) {
  kinds::each<level::input>([](auto it) {
    const int row[] = {1, 2, 3, 4, 2, 6};
    long made[7] = {};
    CHECK(place(hs::copy_if(it(row + 0), it(row + 6), it(made + 0), is_even)) ==
          made + 4);
    CHECK(kinds::holds(made, {2, 4, 2, 6, 0, 0, 0}));
    CHECK(place(hs::remove_copy(it(row + 0), it(row + 6), it(made + 0), 2L)) ==
          made + 4);
    CHECK(kinds::holds(made, {1, 3, 4, 6, 0, 0, 0}));
    CHECK(place(hs::remove_copy_if(it(row + 0), it(row + 6), it(made + 0),
                                   is_even)) == made + 2);
    CHECK(kinds::holds(made, {1, 3, 4, 6, 0, 0, 0}));
    CHECK(place(hs::copy_if(it(row + 0), it(row + 0), it(made + 3), is_even)) ==
          made + 3);
  });
}
CONSTEXPR_TEST(algorithm, copies_and_replaces) {
  kinds::each<level::input>([](auto it) {
    const int row[] = {1, 2, 3, 2};
    long made[5] = {};
    CHECK(place(hs::replace_copy(it(row + 0), it(row + 4), it(made + 0), 2L,
                                 9L)) == made + 4);
    CHECK(kinds::holds(made, {1, 9, 3, 9, 0}));
    CHECK(place(hs::replace_copy_if(it(row + 1), it(row + 4), it(made + 1),
                                    is_even, 7L)) == made + 4);
    CHECK(kinds::holds(made, {1, 7, 3, 7, 0}));
  });
}
CONSTEXPR_TEST(algorithm, copies_in_another_order) {
  kinds::each<level::bidirectional>([](auto it) {
    const int row[] = {1, 2, 3, 4};
    long made[5] = {};
    CHECK(place(hs::reverse_copy(it(row + 0), it(row + 4), it(made + 0))) ==
          made + 4);
    CHECK(kinds::holds(made, {4, 3, 2, 1, 0}));
    CHECK(place(hs::reverse_copy(it(row + 2), it(row + 2), it(made + 0))) ==
          made);
  });
  kinds::each<level::forward>([](auto it) {
    const int row[] = {1, 2, 3, 4};
    long made[5] = {};
    for (int middle = 0; middle <= 4; ++middle) {
      CHECK(place(hs::rotate_copy(it(row + 0), it(row + middle), it(row + 4),
                                  it(made + 0))) == made + 4);
      CHECK_EQ(made[0], (middle % 4) + 1);
      CHECK_EQ(made[3], ((middle + 3) % 4) + 1);
    }
  });
}
