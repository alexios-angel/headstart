// refused: a_constant_cannot_compare_this_type_without_an_equal
#include <headstart/atomic.hpp>

// Nobody knows the bytes behind the letter.
struct with_padding {
  char letter;
  int number;
};
constexpr bool exchange() {
  headstart::atomic<with_padding> value{with_padding{'a', 1}};
  with_padding expected{'a', 1};
  return value.compare_exchange_strong(expected, {'b', 2});
}
static_assert(exchange());
