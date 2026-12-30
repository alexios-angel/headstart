// Deques that a function returns or takes.
#include "../addresses.hpp"

#include <headstart/deque.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(deque, keeps_its_pages_at_another_address) {
  using deque = hs::deque<int>;
  keeps_its_nodes<deque>({}, 4);
  keeps_its_nodes<deque>({3}, 4);
  keeps_its_nodes<deque>({3, 1, 2}, 4);
  does_first<deque>(
      {3, 1, 2}, [](deque &all) { all.pop_back(); },
      [](deque &all) { all.pop_front(); }, [](deque &all) { all.resize(5); },
      [](deque &all) { all.resize(1); },
      [](deque &all) { all.shrink_to_fit(); },
      [](deque &all) { all.insert(all.begin() + 1, 4, 7); });
}
