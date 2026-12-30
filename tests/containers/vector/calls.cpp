// What a vector asks its allocator for, in which order.
// needs: googlemock
#include "check.hpp"

#include <headstart/memory.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

namespace {
class memory_mock {
public:
  MOCK_METHOD(void *, allocate, (hs::size_t bytes));
  MOCK_METHOD(void, deallocate, (void *place, hs::size_t bytes));
  MOCK_METHOD(void, construct, (int value));
  MOCK_METHOD(void, destroy, (int value));
};
template <class T> struct mocked_allocator {
  using value_type = T;
  memory_mock *mock;

  explicit mocked_allocator(memory_mock &with) : mock(&with) {}
  T *allocate(hs::size_t count) {
    return static_cast<T *>(mock->allocate(count * sizeof(T)));
  }
  void deallocate(T *place, hs::size_t count) {
    mock->deallocate(place, count * sizeof(T));
  }
  template <class... Args> void construct(T *place, Args &&...args) {
    hs::construct_at(place, static_cast<Args &&>(args)...);
    mock->construct(*place);
  }
  void destroy(T *place) { mock->destroy(*place); }
  friend bool operator==(const mocked_allocator &a, const mocked_allocator &b) {
    return a.mock == b.mock;
  }
  friend bool operator!=(const mocked_allocator &a, const mocked_allocator &b) {
    return a.mock != b.mock;
  }
};
} // namespace

// It only runs, because a mock isn't for constants.
TEST(vector, leaves_every_element_to_its_allocator) {
  const testing::InSequence in_this_order;
  testing::StrictMock<memory_mock> mock;
  int small[2];
  int large[4];
  EXPECT_CALL(mock, allocate(sizeof(small))).WillOnce(testing::Return(small));
  EXPECT_CALL(mock, construct(1));
  EXPECT_CALL(mock, construct(2));
  EXPECT_CALL(mock, allocate(sizeof(large))).WillOnce(testing::Return(large));
  EXPECT_CALL(mock, construct(3)); // The new one first: it may be an old one.
  EXPECT_CALL(mock, construct(1));
  EXPECT_CALL(mock, destroy(1));
  EXPECT_CALL(mock, construct(2));
  EXPECT_CALL(mock, destroy(2));
  EXPECT_CALL(mock, deallocate(small, sizeof(small)));
  EXPECT_CALL(mock, destroy(3));
  EXPECT_CALL(mock, destroy(1));
  EXPECT_CALL(mock, destroy(2));
  EXPECT_CALL(mock, deallocate(large, sizeof(large)));
  hs::vector<int, mocked_allocator<int>> all{mocked_allocator<int>(mock)};
  all.reserve(2);
  all.push_back(1);
  all.push_back(2);
  all.push_back(3);
  all.pop_back();
}
