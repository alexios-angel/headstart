// needs: c++20
// refused: const object|const-qualified
// The key is const in its element, so no constant can change it.
#include <headstart/map.hpp>

constexpr int another_key() {
  headstart::map<int, int> all{{1, 1}};
  auto node = all.extract(1);
  node.key() = 2;
  return node.key();
}
static_assert(another_key() == 2);
