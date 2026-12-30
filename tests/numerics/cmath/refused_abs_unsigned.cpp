// refused: ambiguous
#include <headstart/cmath.hpp>

// It has no sign to lose, so this is a mistake.
static_assert(headstart::abs(5U) == 5);
