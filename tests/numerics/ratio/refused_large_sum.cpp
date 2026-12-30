// refused: this sum is too large|overflow
#include <headstart/ratio.hpp>

using large = headstart::ratio<9223372036854775807>;
headstart::ratio_add<large, headstart::ratio<1>> larger;
