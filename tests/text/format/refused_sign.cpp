// refused: only_numbers_take_a_sign_or_zeros
#include <headstart/format.hpp>

constexpr auto size = headstart::formatted_size("{:+}", "text");
