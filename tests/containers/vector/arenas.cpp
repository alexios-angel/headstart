// Containers whose allocator can't be made of nothing, as the one of an arena.
#include "../allocators.hpp"
#include "check.hpp"

#include <headstart/deque.hpp>
#include <headstart/flat_map.hpp>
#include <headstart/flat_set.hpp>
#include <headstart/forward_list.hpp>
#include <headstart/list.hpp>
#include <headstart/map.hpp>
#include <headstart/queue.hpp>
#include <headstart/set.hpp>
#include <headstart/stack.hpp>
#include <headstart/string.hpp>
#include <headstart/type_traits.hpp>
#include <headstart/unordered_map.hpp>
#include <headstart/unordered_set.hpp>
#include <headstart/vector.hpp>

#include <memory> // A constant can't make a row of such containers by itself.

namespace hs = headstart;

namespace {
template <class T> using arena = numbered_allocator<T>;
using numbers = hs::vector<int, arena<int>>;
using element = hs::pair<const int, int>;
struct named_numbers {
  int name;
  numbers all;
};

template <class... C>
constexpr int can_begin =
    (0 + ... + (hs::is_default_constructible_v<C> ? 1 : 0));
} // namespace
// They say so, and so does a class that has one.
static_assert(
    can_begin<
        numbers, named_numbers, hs::deque<int, arena<int>>,
        hs::list<int, arena<int>>, hs::forward_list<int, arena<int>>,
        hs::basic_string<char, hs::char_traits<char>, arena<char>>,
        hs::map<int, int, hs::less<int>, arena<element>>,
        hs::multimap<int, int, hs::less<int>, arena<element>>,
        hs::set<int, hs::less<int>, arena<int>>,
        hs::multiset<int, hs::less<int>, arena<int>>,
        hs::unordered_map<int, int, hs::hash<int>, hs::equal_to<int>,
                          arena<element>>,
        hs::unordered_set<int, hs::hash<int>, hs::equal_to<int>, arena<int>>,
        hs::flat_set<int, hs::less<int>, numbers>,
        hs::flat_map<int, int, hs::less<int>, numbers>, hs::stack<int, numbers>,
        hs::queue<int, numbers>, hs::priority_queue<int, numbers>> == 0);
static_assert(
    can_begin<hs::vector<int>, hs::deque<int>, hs::list<int>,
              hs::forward_list<int>, hs::string, hs::map<int, int>,
              hs::multimap<int, int>, hs::set<int>, hs::multiset<int>,
              hs::unordered_map<int, int>, hs::unordered_set<int>,
              hs::flat_set<int>, hs::flat_map<int, int>, hs::stack<int>,
              hs::queue<int>, hs::priority_queue<int>> == 16);

namespace {
/// Puts three of them into a container.
template <class Rows> constexpr void keeps_rows() {
  const arena<int> first(7);
  const arena<int> second(8);
  Rows rows;
  rows.push_back(numbers({1, 2}, first));
  rows.emplace_back(3U, second);
  rows.insert(rows.begin(), numbers({5}, second));
  CHECK_EQ(rows.size(), 3U);
  CHECK(rows.front() == numbers({5}, first));
  CHECK_EQ(rows.back().size(), 3U);
  CHECK_EQ(rows.back().get_allocator().number, 8);
  rows.erase(rows.begin());
  CHECK_EQ(rows.front().back(), 2);
  CHECK_EQ(rows.front().get_allocator().number, 7);
}
} // namespace
CONSTEXPR_20_TEST(vector, keeps_containers_of_an_arena) {
  keeps_rows<hs::vector<numbers>>();
  keeps_rows<hs::deque<numbers>>();
  keeps_rows<hs::list<numbers>>();
}
CONSTEXPR_20_TEST(vector, keeps_objects_that_have_such_a_container) {
  hs::vector<named_numbers> all;
  for (int i = 1; i <= 5; ++i) {
    all.push_back({i, numbers({i, 2 * i}, arena<int>(i))});
  }
  CHECK_EQ(all[4].name, 5);
  CHECK_EQ(all[4].all[1], 10);
  CHECK_EQ(all[1].all.get_allocator().number, 2);
}
