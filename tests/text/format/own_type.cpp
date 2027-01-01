#include "check.hpp"
#include "say.hpp"

namespace {

struct point {
  int x;
  int y;
};
struct grade {
  int value;
};
enum class color { red, green };
struct only_moved {
  constexpr explicit only_moved(int n) : value(n) {}
  only_moved(only_moved &&) = default;
  only_moved &operator=(only_moved &&) = default;
  only_moved(const only_moved &) = delete;
  only_moved &operator=(const only_moved &) = delete;
  ~only_moved() = default;
  int value;
};
struct counter {
  int calls = 0;
};
template <class T> struct box {
  T inside;
};

} // namespace

/// A point as (1, 2), or with the letter p in polar words: "1 by 2".
template <> struct headstart::formatter<point> {
  constexpr auto parse(hs::format_parse_context &from) {
    auto at = from.begin();
    if (at != from.end() && *at == 'w') {
      words = true;
      ++at;
    }
    if (at != from.end() && *at != '}') {
      throw hs::format_error("a point is written with w or nothing");
    }
    return at;
  }
  template <class Context>
  constexpr auto format(const point &p, Context &to) const {
    return words ? hs::format_to(to.out(), "{} by {}", p.x, p.y)
                 : hs::format_to(to.out(), "({}, {})", p.x, p.y);
  }

  bool words = false;
};
/// Everything that a number can have.
template <> struct headstart::formatter<grade> : headstart::formatter<int> {
  template <class Context> constexpr auto format(grade g, Context &to) const {
    return hs::formatter<int>::format(g.value, to);
  }
};
template <>
struct headstart::formatter<color> : headstart::formatter<hs::string_view> {
  constexpr auto format(color c, hs::format_context &to) const {
    return hs::formatter<hs::string_view>::format(
        c == color::red ? "red" : "green", to);
  }
};
template <>
struct headstart::formatter<only_moved> : headstart::formatter<int> {
  constexpr auto format(const only_moved &m, hs::format_context &to) const {
    return hs::formatter<int>::format(m.value, to);
  }
};
/// It changes what it writes, so it takes no const.
template <> struct headstart::formatter<counter> {
  constexpr auto parse(hs::format_parse_context &from) { return from.begin(); }
  constexpr auto format(counter &c, hs::format_context &to) const {
    ++c.calls;
    return hs::format_to(to.out(), "call {}", c.calls);
  }
};
template <class T>
struct headstart::formatter<box<T>> : headstart::formatter<T> {
  template <class Context>
  constexpr auto format(const box<T> &b, Context &to) const {
    auto out = to.out();
    *out++ = '[';
    to.advance_to(out);
    out = hs::formatter<T>::format(b.inside, to);
    *out++ = ']';
    return out;
  }
};

CONSTEXPR_TEST(format, own_formatter) {
  CHECK_EQ(say::with("{}", point{1, 2}), "(1, 2)");
  CHECK_EQ(say::with("{:}", point{1, 2}), "(1, 2)");
  CHECK_EQ(say::with("{:w}", point{1, 2}), "1 by 2");
  CHECK_EQ(say::with("a{0:w}b{0}c", point{1, -2}), "a1 by -2b(1, -2)c");
  CHECK_EQ(say::with("{} {} {}", 1, point{2, 3}, "four"), "1 (2, 3) four");
}

CONSTEXPR_TEST(format, formatter_made_from_another) {
  CHECK_EQ(say::with("{}", grade{5}), "5");
  CHECK_EQ(say::with("{:*^+7d}", grade{5}), "**+5***");
  CHECK_EQ(say::with("{:{}}", grade{5}, 3), "  5");
  CHECK_EQ(say::with("{:>6}|{:.2}", color::red, color::green), "   red|gr");
  CHECK_EQ(say::with("{:04}", box<int>{7}), "[0007]");
  CHECK_EQ(say::with("{:.1f}", box<double>{0.25}), "[0.2]");
  CHECK_EQ(say::with("{}", box<box<int>>{{7}}), "[[7]]");
}

CONSTEXPR_TEST(format, own_type_that_only_moves) {
  const only_moved one(1);
  CHECK_EQ(say::with("{} {:3}", one, only_moved(2)), "1   2");
}

// say::with() takes everything as const.
CONSTEXPR_TEST(format, own_type_that_changes) {
  char text[20]{};
  counter c;
  char *const first = text;
  char *const last = hs::format_to(first, "{} {}", c, c);
  CHECK_EQ(hs::string_view(text, static_cast<hs::size_t>(last - first)),
           "call 1 call 2");
  CHECK_EQ(c.calls, 2);
}

TEST(format, own_mistake) {
  CHECK_EQ(say::mistake("{:x}", point{1, 2}),
           "a point is written with w or nothing");
  CHECK_EQ(say::mistake("{:w", point{1, 2}), "a { has no }");
  CHECK_EQ(say::mistake("{:wx}", point{1, 2}),
           "a point is written with w or nothing");
}

CONSTEXPR_TEST(format, more_than_16_arguments_with_an_own_type) {
  CHECK_EQ(say::with("{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}", 1, 2, 3, 4, 5, 6,
                     7, 8, 9, 10, 11, 12, 13, 14, 15, 16, point{1, 2}, 18),
           "12345678910111213141516(1, 2)18");
}
