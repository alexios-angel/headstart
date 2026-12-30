// refused: deleted|ambiguous
#include <headstart/charconv.hpp>

char text[8];
auto result = headstart::to_chars(text, text + 8, L'1');
