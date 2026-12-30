// Blocks of bytes.
#include "check.hpp"

#include <headstart/detail/blocks.hpp>

namespace hs = headstart;

namespace {
template <class Char>
constexpr hs::ptrdiff_t place_of(const Char *text, hs::size_t from,
                                 hs::size_t count, Char what) {
  return static_cast<const Char *>(hs::detail::find_byte(
             text + from, static_cast<unsigned char>(what), count)) -
         text;
}
} // namespace

// Only at run time, as all functions for blocks. With optimization, GCC works
// this call out while it compiles, and some of its versions count `from` twice
// when __builtin_memchr itself stands in a constexpr function.
TEST(blocks, find_byte_begins_where_it_is_told) {
  CHECK_EQ(place_of("hello", 3, 2, 'l'), 3);
  CHECK_EQ(place_of("hello", 0, 5, 'l'), 2);
}
