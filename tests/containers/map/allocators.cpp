// Which allocator a tree has, and who gives which memory back.
#include "../nodes.hpp"
#include "../trees.hpp"

namespace hs = headstart;

namespace {
template <int Follows> using on = booking_allocator<int, Follows>;
template <int Follows>
using on_pairs = booking_allocator<hs::pair<const int, int>, Follows>;
template <int Follows> using tree = hs::set<int, hs::less<int>, on<Follows>>;
template <int Follows>
using pairs = hs::multimap<int, int, hs::less<int>, on_pairs<Follows>>;

/// Copies, moves and swaps two trees with different allocators.
template <class C, class Alloc>
HEADSTART_CONSTEXPR20 void goes_along(int after_copy, int after_move,
                                      int after_swap) {
  book in;
  {
    C a({element<C>(1), element<C>(2)}, Alloc(in, 1));
    C b({element<C>(3)}, Alloc(in, 2));
    b = a;
    CHECK_EQ(digits(b), 12);
    CHECK_EQ(digits(a), 12);
    CHECK_EQ(b.get_allocator().number, after_copy);
    C c({element<C>(4)}, Alloc(in, 3));
    c = hs::move(a);
    CHECK_EQ(digits(c), 12);
    CHECK_EQ(digits(a), 0);
    CHECK_EQ(c.get_allocator().number, after_move);
    C d({element<C>(5), element<C>(6)}, c.get_allocator());
    if (after_swap != 3) {
      C e({element<C>(7)}, Alloc(in, 4));
      swap(d, e);
      CHECK_EQ(digits(d), 7);
      CHECK_EQ(digits(e), 56);
      CHECK_EQ(d.get_allocator().number, after_swap);
    } else {
      swap(c, d);
      CHECK_EQ(digits(c), 56);
      CHECK_EQ(digits(d), 12);
    }
  }
  CHECK_EQ(in.all_blocks(), 0);
  CHECK_EQ(in.all_living(), 0);
}
} // namespace

CONSTEXPR_20_TEST(map, takes_the_allocator_along) {
  goes_along<tree<never>, on<never>>(2, 3, 3);
  goes_along<tree<copies>, on<copies>>(1, 3, 3);
  goes_along<tree<moves>, on<moves>>(2, 1, 3);
  goes_along<tree<swaps>, on<swaps>>(2, 3, 4);
  goes_along<pairs<never>, on_pairs<never>>(2, 3, 3);
  goes_along<pairs<copies>, on_pairs<copies>>(1, 3, 3);
  goes_along<pairs<moves>, on_pairs<moves>>(2, 1, 3);
  goes_along<pairs<swaps>, on_pairs<swaps>>(2, 3, 4);
}
CONSTEXPR_20_TEST(map, is_made_with_an_allocator) {
  book in;
  {
    const tree<never> a({1, 2, 3}, on<never>(in, 1));
    tree<never> b(a, on<never>(in, 2));
    CHECK_EQ(digits(b), 123);
    const int *const first = &*b.begin();
    tree<never> c(hs::move(b), on<never>(in, 2));
    CHECK(&*c.begin() == first);
    CHECK(b.empty());
    tree<never> d(hs::move(c), on<never>(in, 3));
    CHECK(&*d.begin() != first);
    CHECK_EQ(digits(d), 123);
    CHECK(c.empty());
    CHECK_EQ(in.living[1], 3);
    CHECK_EQ(in.living[2], 0);
    CHECK_EQ(in.living[3], 3);
    const tree<never> e(hs::less<int>(), on<never>(in, 4));
    CHECK(e.empty());
    CHECK_EQ(in.blocks[4], 0);
  }
  CHECK_EQ(in.all_blocks(), 0);
}

// Elements that can only be moved get into the memory of another allocator,
// too.
CONSTEXPR_20_TEST(map, moves_elements_to_another_allocator) {
  using owner = hs::unique_ptr<int>;
  using element = hs::pair<const int, owner>;
  using owners =
      hs::map<int, owner, hs::less<int>, booking_allocator<element, never>>;
  book in;
  {
    owners a(booking_allocator<element, never>(in, 1));
    a[1] = hs::make_unique<int>(10);
    a.try_emplace(2, hs::make_unique<int>(20));
    const int *const ten = a[1].get();
    owners b(hs::move(a), booking_allocator<element, never>(in, 2));
    CHECK(b[1].get() == ten);
    CHECK_EQ(*b[2], 20);
    owners c(booking_allocator<element, never>(in, 3));
    c = hs::move(b);
    CHECK(c[1].get() == ten);
    CHECK(b.empty());
  }
  CHECK_EQ(in.all_blocks(), 0);
  CHECK_EQ(in.all_living(), 0);
}
// The same with a key that can only be moved, which is const in its element.
TEST(map, moves_keys_to_another_allocator) {
  using owner = hs::unique_ptr<int>;
  using element = hs::pair<const owner, int>;
  using owners =
      hs::map<owner, int, hs::less<owner>, booking_allocator<element, never>>;
  book in;
  {
    owners a(booking_allocator<element, never>(in, 1));
    a[hs::make_unique<int>(10)] = 1;
    const int *const ten = a.begin()->first.get();
    owners b(hs::move(a), booking_allocator<element, never>(in, 2));
    CHECK(b.begin()->first.get() == ten);
    CHECK_EQ(b.begin()->second, 1);
  }
  CHECK_EQ(in.all_blocks(), 0);
}
