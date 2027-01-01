// refused: format.. can't write this type
#include <headstart/format.hpp>

struct unknown {};
auto size = headstart::formatted_size("{}", unknown());
