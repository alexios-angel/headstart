// Each type is the one that <cstdint> has.
#include "check.hpp"

#include <headstart/cstdint.hpp>

#include <cstdint>
#include <type_traits>

namespace hs = headstart;

#define SAME(name) static_assert(std::is_same_v<hs::name, std::name>)
SAME(int8_t);
SAME(int16_t);
SAME(int32_t);
SAME(int64_t);
SAME(uint8_t);
SAME(uint16_t);
SAME(uint32_t);
SAME(uint64_t);
SAME(int_fast8_t);
SAME(int_fast16_t);
SAME(int_fast32_t);
SAME(int_fast64_t);
SAME(uint_fast8_t);
SAME(uint_fast16_t);
SAME(uint_fast32_t);
SAME(uint_fast64_t);
SAME(int_least8_t);
SAME(int_least16_t);
SAME(int_least32_t);
SAME(int_least64_t);
SAME(uint_least8_t);
SAME(uint_least16_t);
SAME(uint_least32_t);
SAME(uint_least64_t);
SAME(intmax_t);
SAME(uintmax_t);
SAME(intptr_t);
SAME(uintptr_t);
