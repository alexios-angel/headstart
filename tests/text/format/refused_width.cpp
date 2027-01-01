// refused: a_width_must_be_a_whole_number
#include <headstart/format.hpp>

constexpr auto size = headstart::formatted_size("{:{}}", 1, 2.5);
