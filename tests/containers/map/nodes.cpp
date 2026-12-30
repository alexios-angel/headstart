// Nodes that leave a tree and go into another one.
#include "../nodes.hpp"
#include "../trees.hpp"

namespace hs = headstart;

namespace {
/// The key of the element in a node.
HEADSTART_CONSTEXPR20 int key_in(const hs::set<int>::node_type &node) {
  return node.value();
}
HEADSTART_CONSTEXPR20 int key_in(const hs::map<int, int>::node_type &node) {
  return node.key();
}
} // namespace

CONSTEXPR_20_TEST(map, takes_nodes_out_and_in) {
  with_each_tree([](auto &all) {
    using tree = hs::remove_cvref_t<decltype(all)>;
    all.insert({element<tree>(1), element<tree>(2), element<tree>(3)});
    const auto *const place = &*++all.begin();
    typename tree::node_type node = all.extract(2);
    CHECK(node);
    CHECK(!node.empty());
    CHECK_EQ(key_in(node), 2);
    CHECK_EQ(digits(all), 13);
    CHECK(all.extract(2).empty());
    CHECK_EQ(key_in(all.extract(all.begin())), 1);
    all.insert(static_cast<typename tree::node_type &&>(node));
    CHECK(node.empty());
    CHECK(&*all.begin() == place);
    CHECK_EQ(digits(all), 23);
    const auto third = all.extract(--all.cend());
    CHECK_EQ(key_in(third), 3);
    CHECK_EQ(digits(all), 2);
  });
}
CONSTEXPR_20_TEST(map, says_what_became_of_a_node) {
  hs::map<int, int> all{{1, 10}, {2, 20}};
  hs::map<int, int> more{{2, 21}, {3, 30}};
  auto done = all.insert(more.extract(2));
  CHECK(!done.inserted);
  CHECK(done.position == all.find(2));
  CHECK_EQ(done.node.mapped(), 21);
  all.erase(2);
  done = all.insert(hs::move(done.node));
  CHECK(done.inserted);
  CHECK(done.node.empty());
  CHECK_EQ(done.position->second, 21);
  done = all.insert(hs::map<int, int>::node_type());
  CHECK(!done.inserted);
  CHECK(done.position == all.end());
  CHECK(done.node.empty());
  CHECK_EQ(digits(all), 12);
  // With a hint, one only gets the place, and keeps a node that isn't needed.
  auto node = more.extract(3);
  auto place = all.insert(all.end(), hs::move(node));
  CHECK(place == all.find(3));
  CHECK(node.empty());
  more = {{3, 31}};
  node = more.extract(more.begin());
  place = all.insert(all.begin(), hs::move(node));
  CHECK(place == all.find(3));
  CHECK_EQ(node.mapped(), 31);
  CHECK(all.insert(all.begin(), hs::map<int, int>::node_type()) == all.end());
  CHECK_EQ(all.at(3), 30);
}
CONSTEXPR_20_TEST(map, puts_a_node_near_the_hint) {
  hs::multimap<int, int> all{{2, 1}, {2, 2}, {2, 3}};
  auto node = all.extract(all.begin());
  const auto place = all.insert(++all.begin(), hs::move(node));
  CHECK_EQ(place->second, 1);
  CHECK(place == ++all.begin());
  node = all.extract(2);
  CHECK_EQ(node.mapped(), 2);
  CHECK_EQ(all.insert(hs::move(node))->second, 2);
  CHECK_EQ((--all.end())->second, 2);
}
// The key of a map is const in its element, so a constant can't change it.
TEST(map, gives_an_element_another_key) {
  hs::map<int, int> all{{1, 1}, {2, 2}, {3, 3}};
  const int *const place = &all.at(1);
  auto node = all.extract(1);
  node.key() = 4;
  node.mapped() = 5;
  CHECK(all.insert(hs::move(node)).inserted);
  CHECK_EQ(digits(all), 234);
  CHECK_EQ(all.at(4), 5);
  CHECK(&all.at(4) == place);
}

CONSTEXPR_20_TEST(map, holds_a_node) {
  using node_type = hs::set<int>::node_type;
  hs::set<int> all{1, 2, 3};
  const node_type none;
  CHECK(none.empty());
  CHECK(!none);
  node_type a = all.extract(1);
  node_type b = all.extract(2);
  swap(a, b);
  CHECK_EQ(a.value(), 2);
  a.swap(b);
  CHECK_EQ(a.value(), 1);
  a = hs::move(b);
  CHECK_EQ(a.value(), 2);
  CHECK(b.empty());
  node_type c = hs::move(a);
  CHECK(a.empty());
  CHECK_EQ(c.value(), 2);
  c.value() = 5;
  a = node_type();
  CHECK(a.empty());
  c.swap(a);
  CHECK(c.empty());
  CHECK(all.insert(hs::move(a)).inserted);
  CHECK_EQ(digits(all), 35);
  CHECK((hs::is_same_v<decltype(none.get_allocator()), hs::allocator<int>>));
}
static_assert(hs::is_same_v<hs::map<int, char>::node_type,
                            hs::multimap<int, char, hs::greater<>>::node_type>);
static_assert(hs::is_same_v<hs::set<int>::node_type,
                            hs::multiset<int, hs::greater<int>>::node_type>);
static_assert(!hs::is_copy_constructible_v<hs::set<int>::node_type>);

CONSTEXPR_20_TEST(map, takes_the_elements_of_another_tree) {
  hs::set<int> all{1, 3, 5};
  hs::set<int, hs::greater<>> more{5, 4, 3, 2};
  const int *const four = &*more.find(4);
  all.merge(more);
  CHECK_EQ(digits(all), 12345);
  CHECK_EQ(digits(more), 53);
  CHECK(&*all.find(4) == four);
  hs::multiset<int> many{1, 1, 5, 6, 6};
  all.merge(hs::move(many));
  CHECK_EQ(digits(all), 123456);
  CHECK_EQ(digits(many), 1156);
  many.merge(all);
  CHECK_EQ(digits(many), 1112345566);
  CHECK(all.empty());
  many.merge(many);
  CHECK_EQ(digits(many), 1112345566);
  hs::map<int, int> from{{1, 1}, {2, 2}};
  hs::multimap<int, int> to{{2, 3}};
  to.merge(from);
  CHECK_EQ(digits(to), 122);
  CHECK_EQ((--to.end())->second, 2);
}

// A node goes back to the allocator that made it, and takes it along.
CONSTEXPR_20_TEST(map, gives_a_node_back_to_its_allocator) {
  using tree = hs::set<int, hs::less<int>, booking_allocator<int>>;
  book in;
  {
    tree all({1, 2, 3}, booking_allocator<int>(in, 1));
    tree same(booking_allocator<int>(in, 1));
    tree::node_type node = all.extract(2);
    CHECK_EQ(node.get_allocator().number, 1);
    CHECK_EQ(in.living[1], 3);
    CHECK(same.insert(hs::move(node)).inserted);
    node = all.extract(1);
    all.extract(3);
    CHECK_EQ(in.living[1], 2);
    CHECK_EQ(in.blocks[1], 2);
    tree::node_type other = hs::move(node);
    node = hs::move(other);
    CHECK_EQ(node.get_allocator().number, 1);
    all.merge(same);
    CHECK_EQ(digits(all), 2);
  }
  CHECK_EQ(in.all_blocks(), 0);
  CHECK_EQ(in.all_living(), 0);
}
