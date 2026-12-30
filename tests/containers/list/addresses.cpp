// Lists that a function returns or takes.
#include "../addresses.hpp"

#include <headstart/list.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(list, keeps_its_nodes_at_another_address) {
  using list = hs::list<int>;
  keeps_its_nodes<list>({}, 4);
  keeps_its_nodes<list>({3}, 4);
  keeps_its_nodes<list>({3, 1, 2}, 4);
  does_first<list>(
      {3, 1, 2}, [](list &all) { all.pop_back(); },
      [](list &all) { all.pop_front(); }, [](list &all) { all.sort(); },
      [](list &all) { all.reverse(); }, [](list &all) { all.resize(5); },
      [](list &all) { all.resize(1); },
      [](list &all) { CHECK_EQ(all.remove(3), 1U); },
      [](list &all) { all.splice(all.begin(), returned<list>({4, 5})); },
      [](list &all) { all.merge(returned<list>({4, 5})); });
}
