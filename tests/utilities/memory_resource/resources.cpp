// The resources themselves, and the allocator without a container.
#include "check.hpp"

#include <headstart/memory_resource.hpp>

#include <new>

namespace hs = headstart;
namespace pmr = headstart::pmr;

namespace {
bool fits(const void *place, hs::size_t alignment) {
  return reinterpret_cast<hs::size_t>(place) % alignment == 0;
}
struct alignas(64) wide {
  int number;
  PADDED
};
/// Knows how many there are.
struct counted {
  static inline int alive = 0;
  int number;
  explicit counted(int from) : number(from) {
    if (from < 0) {
      throw from;
    }
    ++alive;
  }
  ~counted() { --alive; }
};
/// Has no memory, but knows how much somebody wanted.
class asked final : public pmr::memory_resource {
  void *do_allocate(hs::size_t bytes, hs::size_t /*alignment*/) override {
    wanted = bytes;
    throw 1;
  }
  void do_deallocate(void * /*place*/, hs::size_t /*bytes*/,
                     hs::size_t /*alignment*/) override {}
  [[nodiscard]] bool
  do_is_equal(const memory_resource &other) const noexcept override {
    return this == &other;
  }

public:
  hs::size_t wanted = 0;
};
} // namespace

TEST(memory_resource, new_and_delete_align_as_they_are_told) {
  pmr::memory_resource *const usual = pmr::new_delete_resource();
  for (hs::size_t alignment = 1; alignment <= 256; alignment *= 2) {
    void *const place = usual->allocate(10, alignment);
    CHECK(fits(place, alignment));
    usual->deallocate(place, 10, alignment);
  }
  CHECK(*usual == *pmr::new_delete_resource());
  CHECK(*usual != *pmr::null_memory_resource());
}

TEST(memory_resource, the_usual_one_can_be_changed) {
  pmr::monotonic_buffer_resource mine;
  pmr::memory_resource *const before = pmr::set_default_resource(&mine);
  CHECK(before == pmr::new_delete_resource());
  CHECK(pmr::polymorphic_allocator<int>().resource() == &mine);
  CHECK(pmr::set_default_resource(nullptr) == &mine);
  CHECK(pmr::get_default_resource() == before);
}

TEST(memory_resource, the_empty_one_throws) {
  bool thrown = false;
  try {
    static_cast<void>(pmr::null_memory_resource()->allocate(1));
  } catch (const std::bad_alloc &) {
    thrown = true;
  }
  CHECK(thrown);
}

TEST(memory_resource, a_buffer_gives_its_own_memory_first) {
  alignas(16) char buffer[128];
  pmr::monotonic_buffer_resource from(buffer, sizeof(buffer),
                                      pmr::null_memory_resource());
  CHECK(from.allocate(100, 1) == buffer);
  CHECK(from.allocate(1, 16) == buffer + 112);
  CHECK(from.allocate(15, 1) == buffer + 113);
  from.release();
  CHECK(from.allocate(128, 8) == buffer);
  CHECK(from.upstream_resource() == pmr::null_memory_resource());
}

TEST(memory_resource, a_buffer_gets_more_when_it_is_full) {
  alignas(16) char buffer[8];
  pmr::monotonic_buffer_resource from(buffer, sizeof(buffer));
  for (int i = 0; i < 1000; ++i) {
    const auto size = static_cast<hs::size_t>(i % 300);
    const auto alignment = hs::size_t{1} << (i % 8);
    auto *const place = static_cast<char *>(from.allocate(size, alignment));
    CHECK(fits(place, alignment));
    for (hs::size_t j = 0; j < size; ++j) {
      place[j] = 'x'; // with a sanitizer: all of it is ours
    }
    from.deallocate(place, size, alignment);
  }
}

TEST(memory_resource, a_size_does_not_wrap_around) {
  const auto most = static_cast<hs::size_t>(-1);
  for (const hs::size_t less : {0U, 1U, 7U, 8U, 9U, 24U, 40U, 5000U}) {
    asked upstream;
    pmr::monotonic_buffer_resource from(&upstream);
    try {
      static_cast<void>(from.allocate(most - less, 8));
    } catch (int) {
    }
    CHECK(upstream.wanted >= most - less);
  }
}

TEST(memory_resource, the_allocator_makes_objects) {
  pmr::polymorphic_allocator<> alloc;
  auto *const one = alloc.new_object<counted>(5);
  CHECK(one->number == 5 && counted::alive == 1);
  alloc.delete_object(one);
  CHECK_EQ(counted::alive, 0);
  try {
    static_cast<void>(alloc.new_object<counted>(-1)); // gives the memory back
  } catch (int) {
  }
  CHECK_EQ(counted::alive, 0);
  wide *const row = alloc.allocate_object<wide>(3);
  CHECK(fits(row, 64));
  alloc.deallocate_object(row, 3);
  void *const bytes = alloc.allocate_bytes(7, 32);
  CHECK(fits(bytes, 32));
  alloc.deallocate_bytes(bytes, 7, 32);
}

CONSTEXPR_20_TEST(memory_resource, the_allocator_works_in_a_constant) {
  pmr::polymorphic_allocator<int> alloc;
  int *const row = alloc.allocate(3);
  for (int i = 0; i < 3; ++i) {
    alloc.construct(row + i, i);
  }
  CHECK_EQ(row[2], 2);
  alloc.deallocate(row, 3);
  int *const one = alloc.new_object<int>(7);
  CHECK_EQ(*one, 7);
  alloc.delete_object(one);
  CHECK(alloc == pmr::polymorphic_allocator<char>());
  CHECK(alloc.select_on_container_copy_construction() == alloc);
}
