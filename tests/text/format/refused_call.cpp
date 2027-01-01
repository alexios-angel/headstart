// needs: c++20
// refused: a_brace_stands_alone
#include <headstart/format.hpp>

// No constant asks for this text. It is checked in any case.
#ifdef __cpp_consteval
headstart::string text() { return headstart::format("100}"); }
#else
#error "GCC 10 finds a_brace_stands_alone only in a constant"
#endif
