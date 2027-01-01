// refused: format.. can't write this type
#include <headstart/format.hpp>

// Who means the address writes a const void *.
int value;
auto size = headstart::formatted_size("{}", &value);
