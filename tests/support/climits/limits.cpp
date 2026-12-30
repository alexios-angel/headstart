// The macros have to mean the same as numeric_limits, and as those of the C
// library, which a program may include as well.
#include "check.hpp"

#include <headstart/climits.hpp>
#include <headstart/limits.hpp>

namespace hs = headstart;

template <class T> constexpr bool holds_from_to(T least, T most) {
  return least == (hs::numeric_limits<T>::min)() &&
         most == (hs::numeric_limits<T>::max)();
}
static_assert(CHAR_BIT == 8 && MB_LEN_MAX >= 4);
static_assert(holds_from_to<char>(CHAR_MIN, CHAR_MAX));
static_assert(holds_from_to<signed char>(SCHAR_MIN, SCHAR_MAX));
static_assert(holds_from_to<unsigned char>(0, UCHAR_MAX));
static_assert(holds_from_to<short>(SHRT_MIN, SHRT_MAX));
static_assert(holds_from_to<unsigned short>(0, USHRT_MAX));
static_assert(holds_from_to<int>(INT_MIN, INT_MAX));
static_assert(holds_from_to<unsigned>(0, UINT_MAX));
static_assert(holds_from_to<long>(LONG_MIN, LONG_MAX));
static_assert(holds_from_to<unsigned long>(0, ULONG_MAX));
static_assert(holds_from_to<long long>(LLONG_MIN, LLONG_MAX));
static_assert(holds_from_to<unsigned long long>(0, ULLONG_MAX));
#if INT_MAX < 1000 || ULLONG_MAX < 1000
#error "the preprocessor has to understand them, too"
#endif

CONSTEXPR_TEST(climits, are_numbers) { CHECK(INT_MIN + INT_MAX == -1); }
