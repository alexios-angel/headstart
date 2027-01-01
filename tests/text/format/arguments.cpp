#include "check.hpp"
#include "say.hpp"

#include <headstart/type_traits.hpp>
#include <headstart/variant.hpp>

namespace {

enum class seen {
  nothing,
  boolean,
  letter,
  whole,
  natural,
  long_whole,
  long_natural,
  small_real,
  real,
  long_real,
  c_text,
  text,
  pointer,
  object,
};
struct look {
  constexpr seen operator()(hs::monostate) const { return seen::nothing; }
  constexpr seen operator()(bool) const { return seen::boolean; }
  constexpr seen operator()(char) const { return seen::letter; }
  constexpr seen operator()(int) const { return seen::whole; }
  constexpr seen operator()(unsigned) const { return seen::natural; }
  constexpr seen operator()(long long) const { return seen::long_whole; }
  constexpr seen operator()(unsigned long long) const {
    return seen::long_natural;
  }
  constexpr seen operator()(float) const { return seen::small_real; }
  constexpr seen operator()(double) const { return seen::real; }
  constexpr seen operator()(long double) const { return seen::long_real; }
  constexpr seen operator()(const char *) const { return seen::c_text; }
  constexpr seen operator()(hs::string_view) const { return seen::text; }
  constexpr seen operator()(const void *) const { return seen::pointer; }
  constexpr seen
  operator()(hs::basic_format_arg<hs::format_context>::handle) const {
    return seen::object;
  }
};

/// What visit() finds in a box for a value.
template <class T> constexpr seen kind_of(T value) {
  const auto store = hs::make_format_args(value);
  const hs::format_args args(store);
  return args.get(0).visit(look{});
}

struct own {};

} // namespace
template <> struct headstart::formatter<own> : headstart::formatter<int> {
  constexpr auto format(own, hs::format_context &to) const {
    return hs::formatter<int>::format(7, to);
  }
};

CONSTEXPR_TEST(format, kinds_of_arguments) {
  CHECK(kind_of(true) == seen::boolean);
  CHECK(kind_of('a') == seen::letter);
  CHECK(kind_of(static_cast<signed char>(1)) == seen::whole);
  CHECK(kind_of(static_cast<unsigned char>(1)) == seen::natural);
  CHECK(kind_of(static_cast<short>(1)) == seen::whole);
  CHECK(kind_of(1) == seen::whole);
  CHECK(kind_of(1U) == seen::natural);
  CHECK(kind_of(1L) ==
        (sizeof(long) == sizeof(int) ? seen::whole : seen::long_whole));
  CHECK(kind_of(1LL) == seen::long_whole);
  CHECK(kind_of(1ULL) == seen::long_natural);
  CHECK(kind_of(1.0F) == seen::small_real);
  CHECK(kind_of(1.0) == seen::real);
  CHECK(kind_of(1.0L) == seen::long_real);
  CHECK(kind_of(hs::string_view("a")) == seen::text);
  CHECK(kind_of(static_cast<const char *>("a")) == seen::c_text);
  CHECK(kind_of(nullptr) == seen::pointer);
  CHECK(kind_of(static_cast<const void *>(nullptr)) == seen::pointer);
  CHECK(kind_of(own{}) == seen::object);
}

CONSTEXPR_TEST(format, get_an_argument) {
  const int a = 1;
  const hs::string_view b = "b";
  const auto store = hs::make_format_args(a, b);
  const hs::format_args args(store);
  CHECK(static_cast<bool>(args.get(0)));
  CHECK(static_cast<bool>(args.get(1)));
  CHECK(!args.get(2));
  CHECK(!args.get(15));
  CHECK(!args.get(16));
  CHECK(!args.get(1000));
  CHECK(!hs::basic_format_arg<hs::format_context>());
  CHECK(args.get(2).visit(look{}) == seen::nothing);
}

CONSTEXPR_TEST(format, get_one_of_many_arguments) {
  const int a = 1;
  const double b = 2;
  const auto store = hs::make_format_args(a, a, a, a, a, a, a, a, a, a, a, a, a,
                                          a, a, a, b, a, b);
  const hs::format_args args(store);
  CHECK(args.get(0).visit(look{}) == seen::whole);
  CHECK(args.get(15).visit(look{}) == seen::whole);
  CHECK(args.get(16).visit(look{}) == seen::real);
  CHECK(args.get(17).visit(look{}) == seen::whole);
  CHECK(args.get(18).visit(look{}) == seen::real);
  CHECK(!args.get(19));
  CHECK(!args.get(1000));
}

CONSTEXPR_TEST(format, nothing_is_behind_32_arguments) {
  const int a = 1;
  const auto store =
      hs::make_format_args(a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a, a,
                           a, a, a, a, a, a, a, a, a, a, a, a, a, a);
  const hs::format_args args(store);
  CHECK(static_cast<bool>(args.get(31)));
  CHECK(!args.get(32));
}

CONSTEXPR_TEST(format, visit_an_argument) {
  const int a = -5;
  const auto store = hs::make_format_args(a);
  const auto arg = hs::format_args(store).get(0);
  const auto is_minus_5 = [](auto value) {
    if constexpr (hs::is_same_v<decltype(value), int>) {
      return value == -5;
    } else {
      return false;
    }
  };
  CHECK(arg.visit(is_minus_5));
  CHECK(hs::visit_format_arg(is_minus_5, arg));
  static_assert(hs::is_same_v<decltype(arg.visit(is_minus_5)), bool>);
  static_assert(hs::is_same_v<decltype(arg.visit<int>(is_minus_5)), int>);
  CHECK_EQ(arg.visit<int>(is_minus_5), 1);
}

CONSTEXPR_TEST(format, arguments_know_their_context) {
  static_assert(
      hs::is_same_v<decltype(hs::basic_format_args(hs::make_format_args())),
                    hs::format_args>);
  static_assert(
      hs::is_same_v<decltype(hs::basic_format_args(hs::make_wformat_args())),
                    hs::wformat_args>);
  CHECK(!hs::format_args(hs::make_format_args()).get(0));
}
