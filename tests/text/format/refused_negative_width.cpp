// refused: a_width_must_not_be_negative
#include <headstart/format.hpp>

constexpr auto size = headstart::formatted_size("{:{}}", 1, -2);
