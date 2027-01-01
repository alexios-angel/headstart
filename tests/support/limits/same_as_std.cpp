// All members are those of std::numeric_limits, for every type of numbers.
#include "check.hpp"

#include <headstart/limits.hpp>

#include <limits>

namespace hs = headstart;

namespace {

// A message shows the type, because it is in the name of the function.
template <class T> constexpr void numbers_agree() {
  using ours = hs::numeric_limits<T>;
  using theirs = std::numeric_limits<T>;
  CHECK_EQ((ours::min)(), (theirs::min)());
  CHECK_EQ((ours::max)(), (theirs::max)());
  CHECK_EQ(ours::lowest(), theirs::lowest());
  CHECK_EQ(ours::epsilon(), theirs::epsilon());
  CHECK_EQ(ours::round_error(), theirs::round_error());
  CHECK_EQ(ours::infinity(), theirs::infinity());
  CHECK_EQ(ours::denorm_min(), theirs::denorm_min());
  CHECK_EQ(ours::quiet_NaN() != ours::quiet_NaN(), ours::has_quiet_NaN);
}

template <class T> constexpr void facts_agree() {
  using ours = hs::numeric_limits<T>;
  using theirs = std::numeric_limits<T>;
  CHECK_EQ(ours::is_specialized, theirs::is_specialized);
  CHECK_EQ(ours::is_signed, theirs::is_signed);
  CHECK_EQ(ours::is_integer, theirs::is_integer);
  CHECK_EQ(ours::is_exact, theirs::is_exact);
  CHECK_EQ(ours::has_infinity, theirs::has_infinity);
  CHECK_EQ(ours::has_quiet_NaN, theirs::has_quiet_NaN);
  CHECK_EQ(ours::has_signaling_NaN, theirs::has_signaling_NaN);
  // Two doubles as one number aren't what it asks for.
  if constexpr (ours::digits != 106) {
    CHECK_EQ(ours::is_iec559, theirs::is_iec559);
  }
  CHECK_EQ(ours::is_bounded, theirs::is_bounded);
  CHECK_EQ(ours::is_modulo, theirs::is_modulo);
  CHECK_EQ(ours::digits, theirs::digits);
  CHECK_EQ(ours::digits10, theirs::digits10);
  CHECK_EQ(ours::max_digits10, theirs::max_digits10);
  CHECK_EQ(ours::radix, theirs::radix);
  CHECK_EQ(ours::min_exponent, theirs::min_exponent);
  CHECK_EQ(ours::min_exponent10, theirs::min_exponent10);
  CHECK_EQ(ours::max_exponent, theirs::max_exponent);
  CHECK_EQ(ours::max_exponent10, theirs::max_exponent10);
  CHECK_EQ(static_cast<int>(ours::round_style),
           static_cast<int>(theirs::round_style));
}

template <class... Ts> constexpr void all_agree() {
  (numbers_agree<Ts>(), ...);
  (facts_agree<Ts>(), ...);
  (facts_agree<const Ts>(), ...);
  (facts_agree<volatile Ts>(), ...);
}

struct no_number {};
struct percent {
  int value;
};

} // namespace

CONSTEXPR_TEST(limits, whole_numbers) {
  all_agree<bool, char, signed char, unsigned char, wchar_t, char16_t, char32_t,
            short, unsigned short, int, unsigned, long, unsigned long,
            long long, unsigned long long>();
}
CONSTEXPR_TEST(limits, floating_point) {
  all_agree<float, double, long double>();
}
CONSTEXPR_TEST(limits, no_number) { facts_agree<no_number>(); }

// Your own type can say what it holds.
template <> class headstart::numeric_limits<percent> {
public:
  static constexpr bool is_specialized = true;
  static constexpr percent(max)() { return percent{100}; }
};
CONSTEXPR_TEST(limits, own_type) {
  CHECK(hs::numeric_limits<percent>::is_specialized);
  CHECK_EQ((hs::numeric_limits<percent>::max)().value, 100);
}

// When it is copied it may lose its signal, so only its kind is looked at.
CONSTEXPR_TEST(limits, signaling_nan) {
  CHECK(hs::numeric_limits<float>::signaling_NaN() !=
        hs::numeric_limits<float>::signaling_NaN());
  CHECK(hs::numeric_limits<double>::signaling_NaN() !=
        hs::numeric_limits<double>::signaling_NaN());
}
