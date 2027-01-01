#include "check.hpp"
#include "say.hpp"

CONSTEXPR_TEST(format, width_of_wide_characters) {
  // Two columns for each character of China, and for a face.
  CHECK_EQ(say::with("{:*<6}", "\xe4\xb8\xad"), "\xe4\xb8\xad****");
  CHECK_EQ(say::with("{:*>6}", "\xe4\xb8\xad\xe6\x96\x87"),
           "**\xe4\xb8\xad\xe6\x96\x87");
  CHECK_EQ(say::with("{:*^5}", "\xf0\x9f\x98\x80"), "*\xf0\x9f\x98\x80**");
  // The standard names these, though they are narrow for Unicode.
  CHECK_EQ(say::with("{:*<3}", "\xe4\xb7\x80"), "\xe4\xb7\x80*");
  CHECK_EQ(say::with("{:*<3}", "\xf0\x9f\x8c\xa1"), "\xf0\x9f\x8c\xa1*");
  CHECK_EQ(say::with("{:*<3}", "\xf0\x9f\xa4\x80"), "\xf0\x9f\xa4\x80*");
}

CONSTEXPR_TEST(format, width_of_narrow_characters) {
  CHECK_EQ(say::with("{:*<3}", "\xc3\xa4"), "\xc3\xa4**");
  CHECK_EQ(say::with("{:*<3}", "\xe2\x82\xac"), "\xe2\x82\xac**");
}

CONSTEXPR_TEST(format, width_of_clusters) {
  // A letter with an accent, a flag, a family, a syllable of Korean.
  CHECK_EQ(say::with("{:*<3}", "e\xcc\x81"), "e\xcc\x81**");
  CHECK_EQ(say::with("{:*<3}", "ae\xcc\x81"), "ae\xcc\x81*");
  CHECK_EQ(say::with("{:*<4}", "\xf0\x9f\x87\xa9\xf0\x9f\x87\xaa"),
           "\xf0\x9f\x87\xa9\xf0\x9f\x87\xaa***");
  CHECK_EQ(say::with("{:*<4}", "\xf0\x9f\x91\xa9\xe2\x80\x8d\xf0\x9f\x91\xa7"),
           "\xf0\x9f\x91\xa9\xe2\x80\x8d\xf0\x9f\x91\xa7**");
  CHECK_EQ(say::with("{:*<4}", "\xe1\x84\x80\xe1\x85\xa1"),
           "\xe1\x84\x80\xe1\x85\xa1**");
  CHECK_EQ(say::with("{:*<3}", "\r\n"), "\r\n**");
  CHECK_EQ(say::with("{:*<3}", "\n\r"), "\n\r*");
}

CONSTEXPR_TEST(format, precision_keeps_clusters_whole) {
  CHECK_EQ(say::with("{:.1}|", "e\xcc\x81x"), "e\xcc\x81|");
  CHECK_EQ(say::with("{:.3}|", "abe\xcc\x81x"), "abe\xcc\x81|");
  CHECK_EQ(say::with("{:.1}|", "\xe4\xb8\xad"), "|");
  CHECK_EQ(say::with("{:.3}|", "\xe4\xb8\xad\xe4\xb8\xad"), "\xe4\xb8\xad|");
  CHECK_EQ(say::with("{:4.3}|", "\xe4\xb8\xad\xe4\xb8\xad"), "\xe4\xb8\xad  |");
  CHECK_EQ(say::with("{:.1}|", "\r\nx"), "\r\n|");
  CHECK_EQ(say::with("{:.0}|", "\xcc\x81x"), "|");
}

CONSTEXPR_TEST(format, width_of_broken_characters) {
  CHECK_EQ(say::with("{:*<4}", "\xe4\xb8"), "\xe4\xb8**");
  CHECK_EQ(say::with("{:*<4}", "a\xff"), "a\xff**");
}
