#include "check.hpp"

#include <headstart/detail/format_spec.hpp>

namespace hs = headstart;

namespace {

using hs::detail::arg_kind;
using spec = hs::detail::format_spec<char>;

/// What a field says behind its colon. It must end at the brace. Nobody keeps
/// it in a constant object, because GCC 16 warns that such a one has no values.
constexpr spec read(hs::string_view text, arg_kind kind = arg_kind::real) {
  hs::format_parse_context from(text, 9);
  spec all;
  hs::detail::text_reader<char>(from).read_spec(kind, all);
  CHECK(from.begin() != from.end() && *from.begin() == '}');
  return all;
}

/// Writes down what read_all() gives it: "a{}b" is a<0>b.
struct listener {
  char each[50]{};
  hs::size_t size = 0;

  constexpr void add_text(const char *first, const char *last) {
    for (; first != last; ++first) {
      each[size++] = *first;
    }
  }
  constexpr void add_field(hs::size_t id, hs::format_parse_context &from) {
    each[size++] = '<';
    each[size++] = static_cast<char>('0' + id);
    for (auto at = from.begin(); *at != '}'; ++at) {
      each[size++] = *at;
      from.advance_to(at + 1);
    }
    each[size++] = '>';
  }
};
constexpr bool hears(hs::string_view text, hs::string_view words) {
  hs::format_parse_context from(text, 9);
  listener all;
  hs::detail::text_reader<char>(from).read_all(all);
  return hs::string_view(static_cast<const char *>(all.each), all.size) ==
         words;
}

} // namespace

CONSTEXPR_TEST(format, text_and_fields) {
  CHECK(hears("", ""));
  CHECK(hears("text", "text"));
  CHECK(hears("{}", "<0>"));
  CHECK(hears("a{}b{}c", "a<0>b<1>c"));
  CHECK(hears("{2}{0:x}{2:}", "<2><0x><2>"));
  CHECK(hears("{{}}{{{}}}", "{}{<0>}"));
}

CONSTEXPR_TEST(format, spec_without_anything) {
  spec all = read("}");
  CHECK(all.fill_size == 1 && all.fill[0] == ' ');
  CHECK(all.align == 0 && all.sign == 0 && all.type == 0);
  CHECK(!all.alternate && !all.zeros);
  CHECK(all.width == 0 && all.precision == -1);
  CHECK(all.width_from == -1 && all.precision_from == -1);
}

CONSTEXPR_TEST(format, spec_with_everything) {
  spec all = read("*^+#012.34Le}");
  CHECK(all.fill_size == 1 && all.fill[0] == '*');
  CHECK(all.align == '^' && all.sign == '+' && all.type == 'e');
  CHECK(all.alternate && all.zeros);
  CHECK(all.width == 12 && all.precision == 34);
}

CONSTEXPR_TEST(format, spec_with_a_fill) {
  CHECK(read("<}").align == '<' && read("<}").fill[0] == ' ');
  CHECK(read("><}").align == '<' && read("><}").fill[0] == '>');
  CHECK(read("<<5}").align == '<' && read("<<5}").fill[0] == '<');
  spec euro = read("\xe2\x82\xac>}");
  CHECK(euro.fill_size == 3 && euro.align == '>');
  CHECK(euro.fill[0] == '\xe2' && euro.fill[2] == '\xac');
  CHECK_EQ(read("\xf0\x9f\x98\x80>}").fill_size, 4);
}

CONSTEXPR_TEST(format, spec_with_numbers_from_arguments) {
  spec in_order = read("{}.{}}");
  CHECK(in_order.width_from == 0 && in_order.precision_from == 1);
  spec by_number = read("{5}.{3}f}");
  CHECK(by_number.width_from == 5 && by_number.precision_from == 3);
  CHECK(by_number.type == 'f');
  CHECK(read("2147483647}").width == 2147483647);
  CHECK(read(".0}").precision == 0);
}
