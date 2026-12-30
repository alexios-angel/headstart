// A program may read <compare> after it has compared iterators for the first
// time. Until then they have no <=>, and no compiler may remember that.
// needs: c++20
#include <headstart/iterator.hpp>

namespace {
constexpr int row[] = {1, 2, 3};
constexpr auto back = headstart::make_reverse_iterator(row + 3);
constexpr auto front = headstart::make_reverse_iterator(row + 1);
constexpr auto taken = headstart::make_move_iterator(row + 0);
static_assert(back < front && front >= back);
static_assert(taken <= taken && !(taken > taken));
} // namespace

#include <compare>

namespace {
static_assert((back <=> front) == std::strong_ordering::less);
static_assert((taken <=> taken) == std::strong_ordering::equal);
} // namespace
