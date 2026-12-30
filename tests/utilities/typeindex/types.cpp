// Types as values.
#include "check.hpp"

#include <headstart/typeindex.hpp>

namespace hs = headstart;

#ifdef __cpp_rtti
CONSTEXPR_TEST(typeindex, tells_types_apart) {
  const hs::type_index number = typeid(int);
  CHECK(number == typeid(int));
#if !HEADSTART_GCC || HEADSTART_GCC >= 12
  // Older ones think that the names of two types may be at the same place.
  CHECK(number != typeid(char));
#endif
}
TEST(typeindex, orders_and_hashes_types) {
  const hs::type_index a = typeid(int);
  const hs::type_index b = typeid(char);
  CHECK((a < b) != (b < a));
  CHECK((a <= b) == (b > a) && (a >= b) == (b <= a));
  CHECK_EQ(hs::hash<hs::type_index>()(a), typeid(int).hash_code());
  CHECK(a.name() == typeid(int).name());
}
#endif
