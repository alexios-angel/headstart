#ifndef HEADSTART_DETAIL_STRING_STORE_HPP
#define HEADSTART_DETAIL_STRING_STORE_HPP

#include "construct.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Where the characters of a string are: inside, if they are few, or in a block
/// of memory. The highest bit of the size says which. It has a place of its
/// own, because a constant may only look at the part of a union that is in use.
///
/// Nothing points into the object, so it can be copied as bytes.
template <class Char> class string_store {
  struct text_block {
    Char *place;
    size_t room;
  };
  // 16 bytes everywhere, although two pointers may need only 8. Then a short
  // text needs no memory on small systems either.
  static constexpr size_t inner_room = (16 / sizeof(Char)) - 1;
  struct inner_text {
    Char text[inner_room + 1];
  };
  static constexpr size_t outside = ~(static_cast<size_t>(-1) >> 1U);

public:
  constexpr string_store() noexcept : inner{} {}

  [[nodiscard]] constexpr bool is_outside() const noexcept {
    return (size_ & outside) != 0;
  }
  [[nodiscard]] constexpr size_t size() const noexcept {
    return size_ & ~outside;
  }
  /// How many characters fit, without the 0 at the end.
  [[nodiscard]] constexpr size_t room() const noexcept {
    return is_outside() ? block.room : inner_room;
  }
  [[nodiscard]] constexpr Char *text() noexcept {
    return is_outside() ? block.place : inner.text;
  }
  [[nodiscard]] constexpr const Char *text() const noexcept {
    return is_outside() ? block.place : inner.text;
  }
  constexpr void set_size(size_t count) noexcept {
    size_ = count | (size_ & outside);
  }
  HEADSTART_TRUSTED_WRITES_BEGIN
  /// Adds a character and a 0 behind it, and says whether there was room.
  [[nodiscard]] constexpr bool add(Char c) noexcept {
    const size_t count = size();
    if (count == room()) {
      return false;
    }
    Char *const end = text() + count;
    end[0] = c;
    end[1] = Char();
    ++size_;
    return true;
  }
  HEADSTART_TRUSTED_WRITES_END
  /// Uses a block for no characters yet.
  constexpr void go_outside(Char *place, size_t room) noexcept {
    detail::make(__builtin_addressof(block), text_block{place, room});
    size_ = outside;
  }

private:
  union {
    inner_text inner;
    text_block block;
  };
  size_t size_ = 0;
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
