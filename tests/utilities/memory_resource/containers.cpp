// Containers whose memory comes from a resource.
#include "check.hpp"

#include <headstart/forward_list.hpp>
#include <headstart/list.hpp>
#include <headstart/map.hpp>
#include <headstart/memory_resource.hpp>
#include <headstart/string.hpp>
#include <headstart/unordered_set.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

namespace {
/// Counts the bytes that somebody still has.
class counter : public hs::pmr::memory_resource {
public:
  int bytes = 0, calls = 0;

private:
  void *do_allocate(hs::size_t size, hs::size_t alignment) override {
    bytes += static_cast<int>(size);
    ++calls;
    return hs::pmr::new_delete_resource()->allocate(size, alignment);
  }
  void do_deallocate(void *place, hs::size_t size,
                     hs::size_t alignment) override {
    bytes -= static_cast<int>(size);
    hs::pmr::new_delete_resource()->deallocate(place, size, alignment);
  }
  bool do_is_equal(const memory_resource &other) const noexcept override {
    return this == &other;
  }
};
constexpr const char *long_text = "a text that has no room in the object";
} // namespace

CONSTEXPR_20_TEST(memory_resource, works_without_one_in_a_constant) {
  hs::pmr::vector<int> numbers = {1, 2, 3};
  numbers.push_back(4);
  hs::pmr::vector<int> others(numbers);
  others = {5};
  numbers.swap(others);
  CHECK(others.size() == 4 && others[3] == 4 && numbers[0] == 5);
  const hs::pmr::string text(long_text);
  CHECK(text == long_text);
  hs::pmr::map<int, int> squares;
  squares[3] = 9;
  CHECK_EQ(squares.at(3), 9);
}

TEST(memory_resource, gives_memory_to_all_containers) {
  counter from;
  {
    hs::pmr::vector<int> numbers({1, 2, 3}, &from);
    CHECK(from.bytes >= 12);
    hs::pmr::list<int> line({1, 2}, &from);
    hs::pmr::forward_list<int> chain({1, 2}, &from);
    CHECK(chain.get_allocator().resource() == &from);
    hs::pmr::unordered_set<int> set(&from);
    set.insert(5);
    const int before = from.calls;
    hs::pmr::map<int, hs::pmr::string> names(&from);
    names.emplace(1, long_text);
    CHECK(from.calls >= before + 2); // the element, and the text in it
    CHECK(names.at(1).get_allocator().resource() == &from);
  }
  CHECK_EQ(from.bytes, 0);
}

TEST(memory_resource, goes_on_to_the_elements) {
  counter from;
  hs::pmr::vector<hs::pmr::string> texts(&from);
  texts.emplace_back(long_text);
  texts.push_back(long_text); // made with the usual resource, then copied
  texts.resize(3);
  for (const auto &text : texts) {
    CHECK(text.get_allocator().resource() == &from);
  }
}

TEST(memory_resource, stays_with_its_container) {
  counter a;
  counter b;
  hs::pmr::vector<int> first({1, 2, 3}, &a);
  hs::pmr::vector<int> second({4}, &b);
  second = static_cast<hs::pmr::vector<int> &&>(first); // has to copy
  CHECK(second.size() == 3 && second[2] == 3);
  CHECK(second.get_allocator().resource() == &b);
  const hs::pmr::vector<int> copy(second);
  CHECK(copy.get_allocator().resource() == hs::pmr::get_default_resource());
  CHECK(copy.get_allocator() != second.get_allocator());
  CHECK(second.get_allocator() == hs::pmr::polymorphic_allocator<char>(&b));
}
