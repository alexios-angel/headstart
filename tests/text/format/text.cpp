#include "check.hpp"
#include "say.hpp"

CONSTEXPR_TEST(format, text_without_fields) {
  CHECK_EQ(say::with(""), "");
  CHECK_EQ(say::with("plain"), "plain");
  CHECK_EQ(say::with("a\nb"), "a\nb");
}

CONSTEXPR_TEST(format, doubled_braces) {
  CHECK_EQ(say::with("{{"), "{");
  CHECK_EQ(say::with("}}"), "}");
  CHECK_EQ(say::with("{{}}"), "{}");
  CHECK_EQ(say::with("{{{{}}}}"), "{{}}");
  CHECK_EQ(say::with("a{{b}}c"), "a{b}c");
  CHECK_EQ(say::with("{{{}}}", 1), "{1}");
  CHECK_EQ(say::with("}}{}{{", 1), "}1{");
}

CONSTEXPR_TEST(format, text_around_fields) {
  CHECK_EQ(say::with("{}", 1), "1");
  CHECK_EQ(say::with("a{}", 1), "a1");
  CHECK_EQ(say::with("{}b", 1), "1b");
  CHECK_EQ(say::with("{}{}", 1, 2), "12");
  CHECK_EQ(say::with("a{}b{}c", 1, 2), "a1b2c");
}

CONSTEXPR_20_TEST(format, text_longer_than_any_buffer) {
  const hs::string a(1000, 'a');
  const hs::string b(600, 'b');
  const hs::string all = hs::format("{}-{}-{:>300}-{}", a, b, 7, a);
  CHECK_EQ(all.size(), 2903u);
  CHECK_EQ(all, a + "-" + b + "-" + hs::string(299, ' ') + "7-" + a);
}
