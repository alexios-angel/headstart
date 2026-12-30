#include "check.hpp"

#include <headstart/charconv.hpp>

namespace hs = headstart;

template <class Result> constexpr void compares(Result good) {
  const Result bad{good.ptr, hs::errc::invalid_argument};
  const Result other{good.ptr + 1, hs::errc()};
  CHECK(good);
  CHECK(!bad);
  CHECK(good == good);
  CHECK(!(good != good));
  CHECK(good != bad);
  CHECK(!(good == bad));
  CHECK(good != other);
  const auto [ptr, ec] = bad;
  CHECK(ptr == good.ptr);
  CHECK(ec == hs::errc::invalid_argument);
}

CONSTEXPR_TEST(charconv, results) {
  char text[2]{};
  compares(hs::to_chars_result{text, hs::errc()});
  compares(hs::from_chars_result{text, hs::errc()});
}
