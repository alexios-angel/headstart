// The functions of the second list of an array. Visual Studio can't cast from a
// base class to such an object in a constant, so the layers don't do that.
#include "check.hpp"

#include <headstart/forward_list.hpp>

CONSTEXPR_20_TEST(forward_list, changes_as_the_second_of_an_array) {
  using list = headstart::forward_list<int>;
  const int numbers[] = {4, 5};
  list both[2];
  list &one = both[1];
  CHECK(one.empty());
  one.push_front(numbers[1]);
  one.push_front(1);
  one.prepend_range(numbers);
  one.insert_after(one.begin(), {7, 7});
  one.erase_after(one.before_begin());
  CHECK((one == list{7, 7, 5, 1, 5}));
  CHECK_EQ(one.front(), 7);
  CHECK(one.cbegin() != one.cend());
  CHECK(one.max_size() > 1000U);
  CHECK(one.get_allocator() == both[0].get_allocator());
  CHECK_EQ(one.unique(), 1U);
  CHECK_EQ(erase(one, 7), 1U);
  one.sort();
  one.reverse();

  both[0] = one;
  CHECK(one == both[0]);
  one.splice_after(one.before_begin(), both[0]);
  CHECK((one == list{5, 5, 1, 5, 5, 1}));
  one.assign({1, 4});
  both[0] = {2, 3};
  CHECK(one < both[0]);
  one.merge(both[0]);
  CHECK((one == list{1, 2, 3, 4}));
  one.swap(both[0]);
  CHECK(one.empty());
  one = static_cast<list &&>(both[0]);
  CHECK_EQ(one.front(), 1);
}
