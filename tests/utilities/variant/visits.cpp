// Calling a function with whatever a variant has.
#include "check.hpp"

#include <headstart/type_traits.hpp>
#include <headstart/utility.hpp>
#include <headstart/variant.hpp>

namespace hs = headstart;

namespace {
using number = hs::variant<int, char, double>;
struct letter {
  constexpr char operator()(int) const { return 'i'; }
  constexpr char operator()(char) const { return 'c'; }
  constexpr char operator()(double) const { return 'd'; }
};
struct is_rvalue {
  template <class T> constexpr bool operator()(T &&) const {
    return !hs::is_lvalue_reference_v<T>;
  }
};
struct named_number : number {
  using number::number;
};
constexpr int both(const number &a, const hs::variant<char, long> &b) {
  return hs::visit(
      [](auto x, auto y) {
        return (static_cast<int>(x) * 10) + static_cast<int>(y);
      },
      a, b);
}
} // namespace

CONSTEXPR_TEST(variant, visit_calls_with_the_value) {
  CHECK_EQ(hs::visit(letter{}, number(1)), 'i');
  CHECK_EQ(hs::visit(letter{}, number('1')), 'c');
  CHECK_EQ(hs::visit(letter{}, number(1.0)), 'd');
  CHECK_EQ(hs::visit(letter{}, named_number('1')), 'c');
}

CONSTEXPR_TEST(variant, visit_keeps_the_kind_of_the_argument) {
  number v = 1;
  CHECK(!hs::visit(is_rvalue{}, v));
  CHECK(hs::visit(is_rvalue{}, hs::move(v)));
  hs::visit([](auto &x) { x += 1; }, v);
  CHECK_EQ(hs::get<int>(v), 2);
  hs::variant<int, int> same(hs::in_place_index<1>, 5);
  hs::visit([](int &x) -> int & { return x; }, same) = 6;
  CHECK_EQ(hs::get<1>(same), 6);
}

CONSTEXPR_TEST(variant, visit_takes_several_variants) {
  using other = hs::variant<char, long>;
  CHECK_EQ(both(number(1), other('\4')), 14);
  CHECK_EQ(both(number(1), other(5L)), 15);
  CHECK_EQ(both(number('\2'), other('\4')), 24);
  CHECK_EQ(both(number('\2'), other(5L)), 25);
  CHECK_EQ(both(number(3.0), other('\4')), 34);
  CHECK_EQ(both(number(3.0), other(5L)), 35);
  CHECK_EQ(hs::visit([] { return 7; }), 7);
}

CONSTEXPR_TEST(variant, visit_can_convert_the_result) {
  const number v = 'a';
  CHECK_EQ(hs::visit<long>([](auto x) { return static_cast<int>(x); }, v), 97L);
  int seen = 0;
  hs::visit<void>([&](auto x) { return seen = static_cast<int>(x); }, v);
  CHECK_EQ(seen, 97);
#if defined(__cpp_explicit_this_parameter)
  CHECK_EQ(v.visit(letter{}), 'c');
  CHECK_EQ(v.visit<int>(letter{}), 'c');
#endif
}
