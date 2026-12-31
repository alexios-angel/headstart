#include "check.hpp"

#include <headstart/random.hpp>
#include <headstart/type_traits.hpp>

#include <sstream>
#include <string>

namespace hs = headstart;

namespace {

/// A stream for a constant. It keeps numbers instead of their digits.
struct number_stream {
  enum : unsigned { none = 0, dec = 1, left = 2, skipws = 4, scientific = 8 };
  unsigned format = 0;
  char filled = '*';
  int digits = 6;
  hs::size_t begin = 0;
  hs::size_t end = 0;
  bool failed = false;
  unsigned long long row[700]{};

  constexpr unsigned flags() const { return format; }
  constexpr unsigned flags(unsigned next) {
    const unsigned before = format;
    format = next;
    return before;
  }
  constexpr char fill() const { return filled; }
  constexpr char fill(char next) {
    const char before = filled;
    filled = next;
    return before;
  }
  constexpr char widen(char c) const { return c; }
  constexpr int precision() const { return digits; }
  constexpr int precision(int next) {
    const int before = digits;
    digits = next;
    return before;
  }
  constexpr bool fail() const { return failed; }

  friend constexpr void operator<<(number_stream &, char) {}
  template <class T, hs::enable_if_t<hs::is_unsigned_v<T>, int> = 0>
  friend constexpr void operator<<(number_stream &to, const T &x) {
    to.row[to.end++] = x;
  }
  template <class T, hs::enable_if_t<hs::is_unsigned_v<T>, int> = 0>
  friend constexpr void operator>>(number_stream &from, T &x) {
    if (from.begin == from.end) {
      from.failed = true;
    } else {
      x = static_cast<T>(from.row[from.begin++]);
    }
  }
};

/// Whether an engine that is read goes on like the one that was written, after
/// so many numbers.
template <class Engine> constexpr bool comes_back(unsigned long long count) {
  Engine engine(7);
  engine.discard(count);
  number_stream stream;
  stream << engine;
  Engine other;
  stream >> other;
  return !stream.fail() && stream.begin == stream.end && other == engine &&
         other() == engine() && stream.format == 0 && stream.filled == '*' &&
         stream.digits == 6;
}

/// Its numbers are those of its state, because nothing changes them any more.
template <unsigned A>
using plain_twister =
    hs::mersenne_twister_engine<unsigned, 32, 5, 3, 17, A, 0, 0, 0, 0, 0, 0, 32,
                                1812433253>;

} // namespace

CONSTEXPR_20_TEST(random, mt19937_comes_back_from_its_text) {
  CHECK(comes_back<hs::mt19937>(0));
  CHECK(comes_back<hs::mt19937>(1));
  CHECK(comes_back<hs::mt19937>(397));
  CHECK(comes_back<hs::mt19937>(624));
  CHECK(comes_back<hs::mt19937>(900));
}
CONSTEXPR_20_TEST(random, mt19937_64_comes_back_from_its_text) {
  CHECK(comes_back<hs::mt19937_64>(0));
  CHECK(comes_back<hs::mt19937_64>(155));
  CHECK(comes_back<hs::mt19937_64>(311));
  CHECK(comes_back<hs::mt19937_64>(500));
}
CONSTEXPR_20_TEST(random, others_come_back_from_their_text) {
  CHECK(comes_back<hs::minstd_rand>(3));
  CHECK(comes_back<hs::ranlux24>(30));
  CHECK(comes_back<hs::ranlux48_base>(7));
  CHECK(comes_back<hs::knuth_b>(5));
  CHECK((comes_back<hs::independent_bits_engine<hs::minstd_rand, 9, unsigned>>(
      2)));
}
// The second number loses its highest bit when it is made, so that there are
// two that could have been before it.
CONSTEXPR_20_TEST(random, small_twisters_come_back_from_their_text) {
  for (unsigned count = 0; count < 12; ++count) {
    CHECK(comes_back<plain_twister<0x9908b0df>>(count));
    CHECK(comes_back<plain_twister<0x1908b0df>>(count));
  }
}

// The standard wants the last 5 numbers, the first of them first.
CONSTEXPR_20_TEST(random, text_of_a_twister) {
  for (unsigned count = 5; count < 12; ++count) {
    plain_twister<0x9908b0df> engine;
    engine.discard(count - 5);
    unsigned last[5]{};
    for (unsigned &number : last) {
      number = engine();
    }
    number_stream stream;
    stream << engine;
    CHECK_EQ(stream.end, 5U);
    for (int i = 0; i < 5; ++i) {
      CHECK_EQ(stream.row[i], last[i]);
    }
  }
}
CONSTEXPR_20_TEST(random, text_of_a_subtraction) {
  hs::subtract_with_carry_engine<unsigned, 4, 1, 3> engine;
  const unsigned last[] = {engine(), engine(), engine()};
  number_stream stream;
  stream << engine;
  CHECK_EQ(stream.end, 4U);
  CHECK(stream.row[0] == last[0] && stream.row[1] == last[1]);
  CHECK(stream.row[2] == last[2] && stream.row[3] < 2);
}
CONSTEXPR_20_TEST(random, text_that_ends_too_early) {
  number_stream stream;
  stream << 5U;
  hs::subtract_with_carry_engine<unsigned, 4, 1, 3> engine;
  const auto before = engine;
  stream >> engine;
  CHECK(stream.fail());
  CHECK(engine == before);
}

// This only runs, because no stream of std works in a constant.
TEST(random, streams_of_std) {
  std::ostringstream to;
  to << std::hex;
  to.fill('*');
  to << hs::discard_block_engine<hs::minstd_rand, 3, 2>(255) << ' ' << 255;
  CHECK_EQ(to.str(), "255 0 ff");
  CHECK_EQ(to.fill(), '*');
  std::wistringstream from(L" 77 1  x");
  hs::discard_block_engine<hs::minstd_rand, 3, 2> engine;
  from >> engine;
  CHECK_EQ(engine.base(), hs::minstd_rand(77));
  const auto before = engine;
  from >> engine;
  CHECK(from.fail());
  CHECK(engine == before);
}
