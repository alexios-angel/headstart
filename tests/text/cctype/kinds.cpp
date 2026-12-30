#include "check.hpp"

#include <headstart/cctype.hpp>

namespace hs = headstart;

/// How many characters of a function's kind there are, from -200 to 999.
template <class Is> constexpr int count(Is is) {
  int all = 0;
  for (int c = -200; c < 1000; ++c) {
    all += is(c) != 0 ? 1 : 0;
  }
  return all;
}

CONSTEXPR_TEST(cctype, know_all_ascii_and_nothing_else) {
  CHECK_EQ(count(hs::isdigit), 10);
  CHECK_EQ(count(hs::islower), 26);
  CHECK_EQ(count(hs::isupper), 26);
  CHECK_EQ(count(hs::isalpha), 52);
  CHECK_EQ(count(hs::isalnum), 62);
  CHECK_EQ(count(hs::isxdigit), 22);
  CHECK_EQ(count(hs::isprint), 95);
  CHECK_EQ(count(hs::isgraph), 94);
  CHECK_EQ(count(hs::ispunct), 32);
  CHECK_EQ(count(hs::iscntrl), 33);
  CHECK_EQ(count(hs::isspace), 6);
  CHECK_EQ(count(hs::isblank), 2);
}
CONSTEXPR_TEST(cctype, know_the_first_and_the_last_of_a_kind) {
  CHECK(hs::isdigit('0') && hs::isdigit('9') && !hs::isdigit('/'));
  CHECK(hs::isalpha('a') && hs::isalpha('Z') && !hs::isalpha('['));
  CHECK(hs::isxdigit('f') && hs::isxdigit('F') && !hs::isxdigit('g'));
  CHECK(hs::isspace(' ') && hs::isspace('\n') && hs::isspace('\r'));
  CHECK(hs::ispunct('!') && hs::ispunct('~') && !hs::ispunct(' '));
  CHECK(hs::iscntrl('\0') && hs::iscntrl(127) && !hs::iscntrl(' '));
  CHECK(!hs::isalpha(-1) && !hs::isprint(-1) && !hs::isalpha(0xe4));
}
CONSTEXPR_TEST(cctype, change_only_letters) {
  CHECK_EQ(hs::tolower('A'), 'a');
  CHECK_EQ(hs::toupper('z'), 'Z');
  CHECK_EQ(hs::tolower('['), '[');
  CHECK_EQ(hs::toupper('{'), '{');
  CHECK_EQ(hs::tolower(-1), -1);
  for (int c = 0; c < 256; ++c) {
    CHECK(hs::isalpha(c) == 0 ? hs::toupper(c) == c && hs::tolower(c) == c
                              : hs::isupper(hs::toupper(c)) != 0 &&
                                    hs::islower(hs::tolower(c)) != 0);
  }
}
