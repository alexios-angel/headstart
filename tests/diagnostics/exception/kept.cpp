// An exception_ptr keeps an exception after its handler, and shares it.
#include "check.hpp"

#include <headstart/exception.hpp>

#include <exception>
#include <type_traits>

CONSTEXPR_20_TEST(exception, no_exception) {
  headstart::exception_ptr none;
  headstart::exception_ptr other = nullptr;
  CHECK(!none);
  CHECK(none == other);
  CHECK(none == nullptr);
  CHECK(!(nullptr != none));
  const headstart::exception_ptr copy = none;
  other = copy;
  swap(none, other);
  none = static_cast<headstart::exception_ptr &&>(other);
  CHECK(none == copy);
}

#ifndef __cpp_constexpr_exceptions
#if HEADSTART_CLANG_11 // See docs/not-constexpr.md.
TEST(exception, nothing_is_caught) {
#else
CONSTEXPR_20_TEST(exception, nothing_is_caught) {
#endif
  CHECK(headstart::current_exception() == nullptr);
  CHECK_EQ(headstart::uncaught_exceptions(), 0);
  const headstart::nested_exception alone;
  CHECK(alone.nested_ptr() == nullptr);
  const headstart::nested_exception copy = alone;
  CHECK(copy.nested_ptr() == nullptr);
  headstart::rethrow_if_nested(5);
  headstart::rethrow_if_nested(headstart::bad_exception());
}
#endif

#if HEADSTART_EXCEPTIONS
namespace {

/// Counts how many of its objects there are.
struct counted {
  explicit counted(int given) noexcept : number(given) { ++alive; }
  counted(const counted &other) noexcept : number(other.number) { ++alive; }
  counted &operator=(const counted &) = delete;
  ~counted() { --alive; }

  int number;
  static int alive;
};
int counted::alive = 0;

/// What is thrown when this one is thrown again, or 0.
template <class Pointer> int number_in(const Pointer &pointer) {
  try {
    if constexpr (std::is_same_v<Pointer, std::exception_ptr>) {
      std::rethrow_exception(pointer);
    } else {
      headstart::rethrow_exception(pointer);
    }
  } catch (const counted &error) {
    return error.number;
  } catch (...) {
    return 0;
  }
}

} // namespace

TEST(exception, keeps_what_was_caught) {
  CHECK(headstart::current_exception() == nullptr);
  headstart::exception_ptr kept;
  try {
    throw counted(7);
  } catch (...) {
    kept = headstart::current_exception();
#if defined(_MSC_VER) // It copies the exception each time, as it may.
    CHECK_EQ(number_in(headstart::current_exception()), 7);
#else
    CHECK(kept == headstart::current_exception());
#endif
  }
  CHECK(headstart::current_exception() == nullptr);
  CHECK_EQ(counted::alive, 1); // still the same object
  headstart::exception_ptr second = kept;
  CHECK(second == kept);
  kept = nullptr;
  CHECK_EQ(number_in(second), 7);
  CHECK_EQ(number_in(second), 7); // it can be thrown any number of times
  CHECK_EQ(counted::alive, 1);
  second = nullptr;
  CHECK_EQ(counted::alive, 0);
}

TEST(exception, made_without_a_throw) {
  headstart::exception_ptr made = headstart::make_exception_ptr(counted(3));
  CHECK(static_cast<bool>(made));
  CHECK_EQ(number_in(made), 3);
  CHECK_EQ(number_in(headstart::make_exception_ptr(5)), 0);
  headstart::exception_ptr taken =
      static_cast<headstart::exception_ptr &&>(made);
  CHECK(taken != nullptr);
  taken = headstart::exception_ptr();
  CHECK_EQ(counted::alive, 0);
}

// A handler of one library sees what the other one has kept.
TEST(exception, shared_with_std) {
  try {
    throw counted(4);
  } catch (...) {
    const headstart::exception_ptr ours = headstart::current_exception();
    const std::exception_ptr theirs = std::current_exception();
    CHECK_EQ(number_in(ours), 4);
    CHECK_EQ(number_in(theirs), 4);
#if defined(_MSC_VER)
    CHECK_EQ(number_in(std::current_exception()), 4);
#else
    CHECK(theirs == std::current_exception());
#endif
  }
  CHECK_EQ(counted::alive, 0);
}

namespace {
struct looks_on_the_way {
  explicit looks_on_the_way(int &where) : seen(where) {}
  looks_on_the_way(const looks_on_the_way &) = delete;
  looks_on_the_way &operator=(const looks_on_the_way &) = delete;
  ~looks_on_the_way() { seen = headstart::uncaught_exceptions(); }
  int &seen;
};
} // namespace

TEST(exception, counts_those_on_the_way) {
  int seen = -1;
  {
    const looks_on_the_way looks(seen);
  }
  CHECK_EQ(seen, 0);
  try {
    const looks_on_the_way looks(seen);
    throw 1;
  } catch (int) {
    CHECK_EQ(headstart::uncaught_exceptions(), 0);
  }
  CHECK_EQ(seen, 1);
}

namespace {
struct lost_file {
  int number;
};
struct lost_page : headstart::exception {
  using headstart::exception::exception;
};
struct has_a_final_say final {};

/// The numbers of the errors that led to this one, from the last to the first.
int causes(const headstart::exception &error) {
  try {
    headstart::rethrow_if_nested(error);
  } catch (const lost_file &file) {
    return file.number;
  }
  return 0;
}
} // namespace

TEST(exception, carries_its_cause) {
  int found = 0;
  try {
    try {
      throw lost_file{12};
    } catch (...) {
      headstart::throw_with_nested(lost_page());
    }
  } catch (const lost_page &page) {
    found = causes(page);
#ifdef __cpp_rtti
    const auto *const nested =
        dynamic_cast<const headstart::nested_exception *>(&page);
    CHECK(nested != nullptr && nested->nested_ptr() != nullptr);
#endif
  }
#ifdef __cpp_rtti
  CHECK_EQ(found, 12);
#else
  CHECK_EQ(found, 0); // a page doesn't say that it has a cause
#endif
  CHECK_EQ(causes(lost_page()), 0); // has none
  headstart::rethrow_if_nested(5);  // can't have one
}

TEST(exception, no_room_for_a_cause) {
  bool as_it_is = false;
  try {
    headstart::throw_with_nested(has_a_final_say());
  } catch (const headstart::nested_exception &) {
    CHECK(false);
  } catch (const has_a_final_say &) {
    as_it_is = true;
  }
  CHECK(as_it_is);
  try {
    headstart::throw_with_nested(5);
  } catch (int number) {
    CHECK_EQ(number, 5);
  }
}
#endif

TEST(exception, handler_can_be_replaced) {
  const headstart::terminate_handler before = headstart::get_terminate();
  const headstart::terminate_handler mine = [] {};
  CHECK(headstart::set_terminate(mine) == before);
  CHECK(headstart::get_terminate() == mine);
  CHECK(std::get_terminate() == mine);
  CHECK(headstart::set_terminate(before) == mine);
}
