// Threads in a constant, where each does its work at once.
#include "check.hpp"

#include <headstart/thread.hpp>

namespace hs = headstart;

namespace {

struct counter {
  int value = 0;
  constexpr void add(int more) { value += more; }
};

} // namespace

CONSTEXPR_20_TEST(thread, calls_a_function_with_its_arguments) {
  int sum = 0;
  hs::thread worker([&sum](int a, int b) { sum = a + b; }, 2, 3);
  CHECK(worker.joinable());
  CHECK(worker.get_id() != hs::thread::id());
  CHECK_EQ(worker.native_handle(), worker.get_id().number());
  worker.join();
  CHECK_EQ(sum, 5);
  CHECK(!worker.joinable());
  CHECK(worker.get_id() == hs::thread::id());
}

CONSTEXPR_20_TEST(thread, calls_a_member_of_an_object) {
  counter one;
  hs::thread worker(&counter::add, &one, 4);
  worker.join();
  CHECK_EQ(one.value, 4);
}

CONSTEXPR_20_TEST(thread, gives_itself_away) {
  int runs = 0;
  hs::thread first([&runs] { ++runs; });
  const hs::thread::id number = first.get_id();
  hs::thread second(static_cast<hs::thread &&>(first));
  CHECK(!first.joinable() && second.get_id() == number);
  first = static_cast<hs::thread &&>(second);
  CHECK(!second.joinable() && first.get_id() == number);
  first.swap(second);
  CHECK(!first.joinable() && second.get_id() == number);
  swap(first, second);
  first.join();
  CHECK(!first.joinable() && !second.joinable());
  CHECK_EQ(runs, 1);
}

CONSTEXPR_TEST(thread, numbers_have_an_order) {
  using id = hs::thread::id;
  constexpr id none;
  const id one(1);
  CHECK(none == id() && none != one && !(none == one));
  CHECK(none < one && none <= one && !(none > one) && !(none >= one));
  CHECK(one > none && one >= none && none <= id() && none >= id());
  CHECK(hs::hash<id>()(one) == hs::hash<id>()(id(1)));
  CHECK(hs::hash<id>()(one) != hs::hash<id>()(none));
}

CONSTEXPR_20_TEST(jthread, asks_to_stop_and_joins_at_the_end) {
  int runs = 0;
  hs::stop_token token;
  {
    hs::jthread worker([&runs] { ++runs; });
    token = worker.get_stop_token();
    CHECK(worker.joinable() && worker.get_id() != hs::jthread::id());
    CHECK(token.stop_possible() && !token.stop_requested());
    CHECK(worker.get_stop_source().get_token() == token);
  }
  CHECK_EQ(runs, 1);
  CHECK(token.stop_requested());
}

CONSTEXPR_20_TEST(jthread, gives_its_token_to_the_function) {
  bool possible = false;
  int sum = 0;
  const auto work = [&](const hs::stop_token &token, int a, int b) {
    possible = token.stop_possible();
    sum = a + b;
  };
  hs::jthread worker(work, 2, 3);
  worker.join();
  CHECK(possible);
  CHECK_EQ(sum, 5);
  CHECK(worker.request_stop() && !worker.request_stop());
}

CONSTEXPR_20_TEST(jthread, gives_itself_away) {
  const hs::jthread none;
  CHECK(!none.joinable() && !none.get_stop_token().stop_possible());
  int first_runs = 0;
  int third_runs = 0;
  hs::jthread first([&first_runs] { ++first_runs; });
  const hs::stop_token token = first.get_stop_token();
  hs::jthread second(static_cast<hs::jthread &&>(first));
  CHECK(!first.joinable() && !first.get_stop_token().stop_possible());
  CHECK(second.joinable() && second.get_stop_token() == token);
  hs::jthread third([&third_runs] { ++third_runs; });
  const hs::stop_token old = third.get_stop_token();
  third = static_cast<hs::jthread &&>(second); // This ends the old one.
  CHECK(old.stop_requested() && !token.stop_requested());
  CHECK_EQ(third_runs, 1);
  CHECK(third.get_stop_token() == token);
  CHECK(!second.joinable() && !second.get_stop_token().stop_possible());
  third.swap(second);
  swap(second, third);
  CHECK(third.get_stop_token() == token);
  third.join();
  CHECK_EQ(first_runs, 1);
}

CONSTEXPR_20_TEST(jthread, stays_as_it_is_when_it_is_assigned_to_itself) {
  hs::jthread worker([] {});
  const hs::jthread::id number = worker.get_id();
  const hs::stop_token token = worker.get_stop_token();
  hs::jthread &same = worker;
  worker = static_cast<hs::jthread &&>(same);
  CHECK(worker.get_id() == number && worker.get_stop_token() == token);
  CHECK(!token.stop_requested());
}

CONSTEXPR_20_TEST(jthread, goes_on_alone_when_it_is_detached) {
  hs::stop_token token;
  {
    hs::jthread worker([] {});
    token = worker.get_stop_token();
    worker.detach();
    CHECK(!worker.joinable());
  }
  CHECK(!token.stop_requested());
}
