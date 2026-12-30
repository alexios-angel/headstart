// The same changes to a variant of ours and to one of std.
#include "check.hpp"

#include <headstart/variant.hpp>
#include <string>
#include <utility>
#include <variant>

namespace hs = headstart;

namespace {
using ours = hs::variant<int, std::string, double>;
using theirs = std::variant<int, std::string, double>;

bool same(const ours &a, const theirs &b) {
  if (a.index() != b.index()) {
    return false;
  }
  return a.index() == 0   ? hs::get<0>(a) == std::get<0>(b)
         : a.index() == 1 ? hs::get<1>(a) == std::get<1>(b)
                          : hs::get<2>(a) == std::get<2>(b);
}
template <class V> void change(V (&v)[2], unsigned random) {
  V &one = v[random & 1];
  V &other = v[(random >> 1) & 1];
  const int value = static_cast<int>(random >> 2) % 40;
  switch ((random >> 9) % 7) {
  case 0:
    one = value;
    break;
  case 1:
    one = std::string(static_cast<unsigned>(value), 'x');
    break;
  case 2:
    one = value * 0.5;
    break;
  case 3:
    one = static_cast<const V &>(other);
    break;
  case 4:
    one.swap(other);
    break;
  case 5:
    one.template emplace<1>(3U, 'y');
    break;
  default:
    V moved = std::move(one);
    one = std::move(moved);
  }
}
} // namespace

TEST(variant, changes_as_that_of_std) {
  ours a[2];
  theirs b[2];
  unsigned state = 1;
  for (int step = 0; step < 20000; ++step) {
    state = (state * 1664525) + 1013904223;
    change(a, state >> 12);
    change(b, state >> 12);
    CHECK(same(a[0], b[0]) && same(a[1], b[1]));
    CHECK_EQ(a[0] < a[1], b[0] < b[1]);
    CHECK_EQ(a[0] == a[1], b[0] == b[1]);
  }
}
