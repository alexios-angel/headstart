// The vector of compile-time-containers under our name. Its own tests are
// there. This one shows that it works with everything that is here.
#include "check.hpp"

#include <headstart/algorithm.hpp>
#include <headstart/inplace_vector.hpp>
#include <headstart/iterator.hpp>
#include <headstart/memory.hpp>
#include <headstart/span.hpp>
#include <headstart/type_traits.hpp>
#include <headstart/vector.hpp>

#include <cstddef>
#include <iterator>

namespace hs = headstart;

static_assert(hs::is_trivially_copyable_v<hs::inplace_vector<int, 4>>);
static_assert(hs::is_same_v<hs::inplace_vector<int, 4>::value_type, int>);
// <cstddef> has the same std::byte as the header for ctc.
static_assert(sizeof(std::byte) == 1 && std::byte{3} != std::byte{4});

CONSTEXPR_TEST(inplace_vector, algorithms_sort_and_find) {
  hs::inplace_vector<int, 8> row{3, 1, 2};
  row.push_back(5);
  hs::sort(row.begin(), row.end());
  CHECK_EQ(row.size(), 4U);
  CHECK_EQ(row[0] * 1000 + row[1] * 100 + row[2] * 10 + row[3], 1235);
  CHECK(hs::find(row.begin(), row.end(), 5) == row.end() - 1);
  row.erase(hs::remove(row.begin(), row.end(), 2), row.end());
  CHECK_EQ(row.size(), 3U);
  CHECK_EQ(hs::erase(row, 3) + hs::erase_if(row, [](int x) { return x > 4; }),
           2U);
}
CONSTEXPR_TEST(inplace_vector, says_when_it_is_full) {
  hs::inplace_vector<int, 2> row;
  CHECK(row.try_push_back(1) != nullptr && row.try_push_back(2) != nullptr);
  CHECK(row.try_push_back(3) == nullptr);
  const hs::span<int> all(row.begin(), row.end());
  CHECK_EQ(all.front() * 10 + all.back(), 12);
}
CONSTEXPR_20_TEST(inplace_vector, owners_end_with_it) {
  const auto five = hs::make_shared<int>(5);
  {
    hs::inplace_vector<hs::shared_ptr<int>, 3> row;
    row.push_back(five);
    row.emplace_back(five);
    CHECK_EQ(five.use_count(), 3);
    row.pop_back();
    CHECK_EQ(five.use_count(), 2);
  }
  CHECK_EQ(five.use_count(), 1);
}

namespace {
/// A number that a move takes away, even a move to itself. Nothing has to end
/// with it, so the row makes room for several of them at once.
struct ticket {
  int number = 0;

  constexpr ticket() = default;
  constexpr explicit ticket(int value) : number(value) {}
  constexpr ticket(const ticket &) = default;
  constexpr ticket(ticket &&other) noexcept : number(other.number) {
    other.number = 0;
  }
  constexpr ticket &operator=(const ticket &) = default;
  constexpr ticket &operator=(ticket &&other) noexcept {
    number = other.number;
    other.number = 0;
    return *this;
  }
  friend constexpr bool operator==(const ticket &a, const ticket &b) {
    return a.number == b.number;
  }
};

/// Erases nothing in front of the first element, and puts nothing there.
template <class Row> constexpr void stays_as_it_is(const Row &before) {
  const typename Row::value_type more[1]{};
  Row row = before;
  row.erase(row.begin(), row.begin());
  CHECK(row == before);
  row = before;
  row.insert(row.begin(), more, more);
  CHECK(row == before);
  row = before;
  row.insert(row.begin(), 0, more[0]);
  CHECK(row == before);
}
} // namespace
CONSTEXPR_TEST(inplace_vector, keeps_tickets_if_nothing_changes) {
  stays_as_it_is(hs::inplace_vector<ticket, 4>{ticket(1), ticket(2)});
}
// A vector is empty after a move to itself, too.
CONSTEXPR_20_TEST(inplace_vector, keeps_vectors_if_nothing_changes) {
  using numbers = hs::vector<int>;
  stays_as_it_is(hs::inplace_vector<numbers, 4>{numbers{1}, numbers{2, 3}});
}
