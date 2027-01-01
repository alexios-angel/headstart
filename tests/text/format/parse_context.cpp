#include "check.hpp"
#include "constant.hpp"

#include <headstart/detail/format_spec.hpp>
#include <headstart/type_traits.hpp>

namespace hs = headstart;

namespace {

/// Asks for an argument of three, by its number.
template <hs::size_t Id> struct check_id {
  constexpr void operator()() const {
    hs::format_parse_context all("", 3);
    all.check_arg_id(Id);
  }
};
/// Asks for the next one so many times.
template <int Count> struct count_ids {
  constexpr void operator()() const {
    hs::format_parse_context all("", 3);
    for (int i = 0; i < Count; ++i) {
      static_cast<void>(all.next_arg_id());
    }
  }
};

} // namespace

CONSTEXPR_TEST(format, constant_knows_how_many_arguments_there_are) {
  CHECK(is_constant<check_id<2>>(0));
  CHECK(!is_constant<check_id<3>>(0));
  CHECK(is_constant<count_ids<3>>(0));
  CHECK(!is_constant<count_ids<4>>(0));
}

CONSTEXPR_TEST(format, parse_context_has_the_text) {
  const hs::string_view text = "abc";
  hs::format_parse_context all(text);
  CHECK(all.begin() == text.begin() && all.end() == text.end());
  all.advance_to(text.begin() + 2);
  CHECK(all.begin() == text.begin() + 2 && all.end() == text.end());
}

CONSTEXPR_TEST(format, parse_context_counts_arguments) {
  hs::format_parse_context all("", 3);
  CHECK_EQ(all.next_arg_id(), 0u);
  CHECK_EQ(all.next_arg_id(), 1u);
  CHECK_EQ(all.next_arg_id(), 2u);
}

CONSTEXPR_TEST(format, parse_context_takes_numbers) {
  hs::format_parse_context all("", 3);
  all.check_arg_id(2);
  all.check_arg_id(0);
  all.check_arg_id(2);
}

CONSTEXPR_TEST(format, parse_context_stays_where_it_is) {
  using context = hs::format_parse_context;
  static_assert(!hs::is_copy_constructible_v<context>);
  static_assert(!hs::is_copy_assignable_v<context>);
  static_assert(hs::is_same_v<context::char_type, char>);
  static_assert(hs::is_same_v<context::iterator, context::const_iterator>);
  static_assert(
      hs::is_same_v<context::iterator, hs::string_view::const_iterator>);
  CHECK(true);
}

TEST(format, parse_context_wants_one_way) {
  const auto throws = [](auto use) {
    hs::format_parse_context all("", 3);
    try {
      use(all);
    } catch (const hs::format_error &) {
      return true;
    }
    return false;
  };
  CHECK(throws([](auto &all) {
    static_cast<void>(all.next_arg_id());
    all.check_arg_id(0);
  }));
  CHECK(throws([](auto &all) {
    all.check_arg_id(0);
    static_cast<void>(all.next_arg_id());
  }));
}
