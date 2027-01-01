// Errors as numbers with a meaning.
#include "check.hpp"

#include <headstart/system_error.hpp>

#include <cstdlib>

namespace hs = headstart;

CONSTEXPR_20_TEST(error_code, is_no_error_at_first) {
  hs::error_code code;
  CHECK(!code);
  CHECK_EQ(code.value(), 0);
  CHECK(code.category() == hs::system_category());
  CHECK(code == hs::error_condition());
  code = hs::make_error_code(hs::errc::io_error);
  CHECK(static_cast<bool>(code));
  CHECK(code.category() == hs::generic_category());
  code.clear();
  CHECK(!code && code.category() == hs::system_category());
}

CONSTEXPR_20_TEST(error_code, says_what_it_means) {
  const auto code = hs::make_error_code(hs::errc::no_such_file_or_directory);
  CHECK(code.message() == "No such file or directory");
  CHECK(code.default_error_condition().message() == code.message());
  const hs::error_code none(-5, hs::system_category());
  CHECK(!none.message().empty());
}

CONSTEXPR_20_TEST(error_code, is_asked_by_a_condition) {
  constexpr int number = static_cast<int>(hs::errc::timed_out);
  hs::error_code code(number, hs::system_category());
  CHECK(code == hs::errc::timed_out);
  CHECK(hs::errc::timed_out == code);
  CHECK(code != hs::errc::io_error);
  CHECK(hs::errc::io_error != code);
  // The same number of another category is another error.
  CHECK(code != hs::make_error_code(hs::errc::timed_out));
  CHECK(code == hs::error_code(number, hs::system_category()));
  code.assign(number, hs::generic_category());
  CHECK(code == hs::errc::timed_out);
  CHECK(code == hs::make_error_code(hs::errc::timed_out));
}

CONSTEXPR_20_TEST(error_condition, is_what_a_program_asks_for) {
  hs::error_condition condition;
  CHECK(!condition && condition.value() == 0);
  CHECK(condition.category() == hs::generic_category());
  condition = hs::errc::bad_address;
  CHECK(static_cast<bool>(condition));
  CHECK(condition == hs::make_error_condition(hs::errc::bad_address));
  CHECK(condition != hs::error_condition(hs::errc::io_error));
  CHECK(condition.message() == "Bad address");
  condition.assign(5, hs::system_category());
  CHECK(condition.category() == hs::system_category());
  condition.clear();
  CHECK(!condition);
}

CONSTEXPR_20_TEST(error_category, the_system_knows_the_errors_of_posix) {
  CHECK(hs::generic_category().name() == hs::string_view("generic"));
  CHECK(hs::system_category().name() == hs::string_view("system"));
  CHECK(hs::generic_category() != hs::system_category());
  const auto known = hs::system_category().default_error_condition(
      static_cast<int>(hs::errc::broken_pipe));
  CHECK(known.category() == hs::generic_category());
  const auto unknown = hs::system_category().default_error_condition(12345);
  CHECK(unknown.category() == hs::system_category());
  CHECK_EQ(unknown.value(), 12345);
}

// Errors of one category are sorted by their numbers.
CONSTEXPR_20_TEST(error_code, has_an_order) {
  const hs::error_code two(2, hs::generic_category());
  const hs::error_code three(3, hs::generic_category());
  CHECK(two < three && !(three < two) && !(two < two));
  const hs::error_condition four(4, hs::generic_category());
  const hs::error_condition five(5, hs::generic_category());
  CHECK(four < five && !(five < four));
}
TEST(error_code, is_sorted_by_category_first) {
  const hs::error_code a(5, hs::generic_category());
  const hs::error_code b(5, hs::system_category());
  CHECK((a < b) != (b < a));
  CHECK((a < b) == (hs::generic_category() < hs::system_category()));
  CHECK((hs::error_code(9, hs::generic_category()) < b) == (a < b));
}

TEST(error_code, has_a_hash) {
  const hs::hash<hs::error_code> code_hash;
  const hs::hash<hs::error_condition> condition_hash;
  const auto code = hs::make_error_code(hs::errc::io_error);
  CHECK_EQ(code_hash(code), code_hash(hs::error_code(code)));
  CHECK(code_hash(code) != code_hash(hs::error_code()));
  CHECK(code_hash(code) != code_hash(hs::make_error_code(hs::errc::timed_out)));
  const hs::error_condition condition(hs::errc::io_error);
  CHECK_EQ(condition_hash(condition), condition_hash(condition));
}

// Who uses an error when the program ends finds its category still there.
struct last_words {
  ~last_words() {
    if (hs::make_error_code(hs::errc::io_error).message().empty()) {
      std::abort();
    }
  }
};
static const last_words speaks_at_the_end;

namespace {
struct collected {
  hs::string text;
  collected &operator<<(const char *more) {
    text += more;
    return *this;
  }
  collected &operator<<(char more) {
    text += more;
    return *this;
  }
  collected &operator<<(int more) {
    text += static_cast<char>('0' + more);
    return *this;
  }
};
} // namespace
TEST(error_code, is_written_to_a_stream) {
  collected out;
  out << hs::error_code(7, hs::system_category());
  CHECK(out.text == "system:7");
}
