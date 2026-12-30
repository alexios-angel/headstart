// Comparisons of whole trees.
#include "../nodes.hpp"
#include "../trees.hpp"

#include <headstart/compare.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

CONSTEXPR_20_TEST(map, compares_trees) {
  with_each_tree([](const auto &none) {
    using tree = hs::remove_cvref_t<decltype(none)>;
    const tree some{element<tree>(1), element<tree>(2)};
    CHECK(some == tree(some));
    is_smaller(none, some);
    is_smaller(some, tree{element<tree>(1), element<tree>(3)});
    is_smaller(some,
               tree{element<tree>(1), element<tree>(2), element<tree>(3)});
    is_smaller(tree{element<tree>(1), element<tree>(2), element<tree>(9)},
               tree{element<tree>(1), element<tree>(3)});
  });
}
// The elements are compared, not only their keys, and not with key_comp().
CONSTEXPR_20_TEST(map, compares_the_values_too) {
  using numbers = hs::map<int, int, hs::greater<int>>;
  is_smaller(numbers{{1, 1}, {2, 2}}, numbers{{1, 1}, {2, 3}});
  is_smaller(numbers{{1, 1}, {2, 2}}, numbers{{3, 1}});
  const hs::multimap<int, char> a{{1, 'a'}, {1, 'b'}};
  const hs::multimap<int, char> b{{1, 'b'}, {1, 'a'}};
  is_smaller(a, b);
}

// A copy shares nothing with what it was made of.
CONSTEXPR_20_TEST(map, compares_copies) {
  using row = hs::vector<int>;
  hs::map<row, row> all{{{1, 1}, {1}}, {{2, 2}, {2}}};
  const auto copy = all;
  CHECK(copy == all);
  all[row{2, 2}].push_back(3);
  is_smaller(copy, all);
}
