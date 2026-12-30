// Operators as objects, references and hashes.
#include "check.hpp"

#include <headstart/functional.hpp>

namespace hs = headstart;

CONSTEXPR_TEST(functional, operators_are_objects) {
  CHECK_EQ(hs::plus<int>()(2, 3), 5);
  CHECK_EQ(hs::minus<>()(2, 3L), -1L);
  CHECK_EQ(hs::multiplies<>()(2, 3), 6);
  CHECK_EQ(hs::divides<>()(7, 2), 3);
  CHECK_EQ(hs::modulus<>()(7, 2), 1);
  CHECK_EQ(hs::negate<>()(7), -7);
  CHECK(hs::equal_to<>()(7, 7L));
  CHECK(hs::not_equal_to<>()(7, 8));
  CHECK(hs::less<int>()(7, 8));
  CHECK(!hs::less<int>()(8, 8));
  CHECK(hs::greater<>()(8, 7));
  CHECK(hs::less_equal<>()(8, 8));
  CHECK(hs::greater_equal<>()(8, 8));
  CHECK(hs::logical_and<>()(true, 1));
  CHECK(!hs::logical_or<>()(false, 0));
  CHECK(hs::logical_not<>()(0));
  CHECK_EQ(hs::bit_and<>()(6, 3), 2);
  CHECK_EQ(hs::bit_or<>()(6, 3), 7);
  CHECK_EQ(hs::bit_xor<>()(6, 3), 5);
  CHECK_EQ(hs::bit_not<>()(0), -1);
  CHECK_EQ(hs::identity()(4), 4);
}

CONSTEXPR_TEST(functional, ranges_compare_with_less_and_equal) {
  CHECK(hs::ranges::equal_to()(4, 4L));
  CHECK(hs::ranges::not_equal_to()(4, 5));
  CHECK(hs::ranges::less()(4, 5));
  CHECK(hs::ranges::greater()(5, 4));
  CHECK(hs::ranges::less_equal()(5, 5));
  CHECK(!hs::ranges::greater_equal()(4, 5));
}

CONSTEXPR_TEST(functional, reference_wrapper_is_assigned_like_a_value) {
  int a = 1;
  int b = 2;
  auto r = hs::ref(a);
  r = hs::ref(b);
  r.get() = 5;
  CHECK_EQ(a, 1);
  CHECK_EQ(b, 5);
  const int c = hs::cref(b);
  CHECK_EQ(c, 5);
  auto twice = [](int x) { return 2 * x; };
  CHECK_EQ(hs::ref(twice)(4), 8);
}

namespace {
enum class color : signed char { red = -1, blue = 2 };
struct unknown {};
} // namespace
static_assert(!hs::is_constructible_v<hs::hash<unknown>>);

CONSTEXPR_TEST(functional, equal_values_have_equal_hashes) {
  CHECK_EQ(hs::hash<int>()(5), 5u);
  CHECK_EQ(hs::hash<color>()(color::blue), 2u);
  CHECK(hs::hash<long long>()(1LL << 40) != hs::hash<long long>()(0));
  CHECK_EQ(hs::hash<hs::nullptr_t>()(nullptr), 0u);
}

// GCC 10 has nothing that shows a constant the bits of a double.
#if HEADSTART_GCC == 10
TEST(functional, zeros_have_one_hash) {
#else
CONSTEXPR_TEST(functional, zeros_have_one_hash) {
#endif
  CHECK_EQ(hs::hash<double>()(0.0), hs::hash<double>()(-0.0));
  CHECK(hs::hash<double>()(1.0) != hs::hash<double>()(2.0));
  CHECK(hs::hash<float>()(1.0F) != hs::hash<float>()(2.0F));
  CHECK_EQ(hs::hash<long double>()(0.0L), hs::hash<long double>()(-0.0L));
  CHECK(hs::hash<long double>()(1.0L) !=
        hs::hash<long double>()(1.0L + 0x1p-52L));
}

namespace {
template <hs::size_t N, class Char> constexpr bool every_byte_counts() {
  Char text[N] = {};
  const auto before = hs::detail::hash_text(text, N);
  for (Char &c : text) {
    c = 1;
    if (hs::detail::hash_text(text, N) == before) {
      return false;
    }
    c = 0;
  }
  return hs::detail::hash_text(text, N - 1) != before;
}
constexpr char sentence[] = "The hash of a text is the same everywhere.";
constexpr auto sentence_hash = hs::detail::hash_text(sentence, 42);
} // namespace

CONSTEXPR_TEST(functional, every_letter_changes_the_hash) {
  CHECK((every_byte_counts<1, char>()));
  CHECK((every_byte_counts<7, char>()));
  CHECK((every_byte_counts<8, char>()));
  CHECK((every_byte_counts<9, char>()));
  CHECK((every_byte_counts<17, char>()));
  CHECK((every_byte_counts<40, char>()));
  CHECK((every_byte_counts<9, char16_t>()));
  CHECK((every_byte_counts<9, char32_t>()));
}

// A table made in a constant is read when the program runs.
TEST(functional, constants_have_the_hashes_of_the_program) {
  for (int length = 0; length < 42; ++length) {
    CHECK_EQ(hs::detail::hash_text(sentence, 42), sentence_hash);
  }
  int x = 0;
  CHECK_EQ(hs::hash<int *>()(&x), reinterpret_cast<hs::size_t>(&x));
}

CONSTEXPR_TEST(functional, references_compare_what_they_refer_to) {
  const int a = 1;
  const int b = 1;
  CHECK(hs::ref(a) == hs::ref(b));
  CHECK(hs::ref(a) == 1);
  CHECK(&hs::cref(hs::ref(b)).get() == &b);
}
