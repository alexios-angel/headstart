// refused: no match for|invalid operands|no operator|not define this operator
#include <headstart/utility.hpp>

struct plain {};
bool wrong = headstart::pair<int, plain>() == headstart::pair<int, plain>();
