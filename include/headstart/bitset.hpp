#ifndef HEADSTART_BITSET_HPP
#define HEADSTART_BITSET_HPP

#include "detail/bits.hpp"
#include "string.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <bitset>: a row of switches whose length is a part of its type.

namespace headstart {
inline namespace HEADSTART_ABI {

/// N bits, 64 of them in each number.
///
///     constexpr hs::bitset<8> flags("1010");
///     static_assert(flags.count() == 2 && flags[1] && flags.to_ulong() == 10);
///
/// Bit 0 is the last character of a text, as with written numbers.
template <size_t N> class bitset {
  using word = unsigned long long;
  static constexpr size_t words = N == 0 ? 1 : (N + 63) / 64;
  /// The bits of the last number that count. The others are always 0.
  static constexpr word used =
      N == 0 ? 0 : ~static_cast<word>(0) >> ((64 - (N % 64)) % 64);

public:
  /// One bit, as something that can be assigned to.
  class reference {
    friend class bitset;
    constexpr reference(word &where, size_t index) noexcept
        : where_(__builtin_addressof(where)), bit_(index % 64) {}

  public:
    constexpr reference(const reference &) noexcept = default;
    constexpr reference &operator=(bool value) noexcept {
      *where_ =
          (*where_ & ~(word{1} << bit_)) | (static_cast<word>(value) << bit_);
      return *this;
    }
    // NOLINTNEXTLINE(bugprone-unhandled-self-assignment): it copies a bit.
    constexpr reference &operator=(const reference &other) noexcept {
      return *this = static_cast<bool>(other);
    }
    [[nodiscard]] constexpr operator bool() const noexcept {
      // With `*where_ >> bit_ & 1U`, Visual Studio 2022 ends with an internal
      // error in a constant.
      return (*where_ & (word{1} << bit_)) != 0;
    }
    [[nodiscard]] constexpr bool operator~() const noexcept {
      return !static_cast<bool>(*this);
    }
    constexpr reference &flip() noexcept { return *this = ~*this; }

  private:
    word *where_;
    size_t bit_;
  };

  constexpr bitset() noexcept = default;
  /// The bits of a number, of which those that have no place are lost.
  constexpr bitset(unsigned long long value) noexcept
      : words_{words == 1 ? value & used : value} {}
  /// Reads a text of `zero` and `one`, and throws invalid_argument at any other
  /// character. If it is too long, its first N characters count.
  template <class Char, class Traits>
  constexpr explicit bitset(basic_string_view<Char, Traits> text,
                            size_t from = 0, size_t count = dynamic_length,
                            Char zero = Char('0'), Char one = Char('1')) {
    read(text.substr(from, count), zero, one);
  }
  template <class Char, class Traits, class Alloc>
  HEADSTART_CONSTEXPR20 explicit bitset(
      const basic_string<Char, Traits, Alloc> &text, size_t from = 0,
      size_t count = dynamic_length, Char zero = Char('0'),
      Char one = Char('1'))
      : bitset(basic_string_view<Char, Traits>(text), from, count, zero, one) {}
  template <class Char, enable_if_t<detail::is_character<Char>, int> = 0>
  constexpr explicit bitset(const Char *text, size_t count = dynamic_length,
                            Char zero = Char('0'), Char one = Char('1')) {
    read(count == dynamic_length ? basic_string_view<Char>(text)
                                 : basic_string_view<Char>(text, count),
         zero, one);
  }

  [[nodiscard]] static constexpr size_t size() noexcept { return N; }
  /// How many bits are set.
  [[nodiscard]] constexpr size_t count() const noexcept {
    size_t all = 0;
    for (const word each : words_) {
      all += static_cast<size_t>(detail::count_ones(each));
    }
    return all;
  }
  [[nodiscard]] constexpr bool all() const noexcept {
    for (size_t i = 0; i + 1 < words; ++i) {
      if (~words_[i] != 0) {
        return false;
      }
    }
    return words_[words - 1] == used;
  }
  [[nodiscard]] constexpr bool any() const noexcept { return !none(); }
  [[nodiscard]] constexpr bool none() const noexcept {
    return *this == bitset();
  }
  /// Whether a bit is set. Throws out_of_range when it isn't there.
  [[nodiscard]] constexpr bool test(size_t index) const {
    return (*this)[checked(index)];
  }
  [[nodiscard]] constexpr bool operator[](size_t index) const noexcept {
    HEADSTART_EXPECT(index < N, "a bitset has no such bit");
    return (words_[index / 64] >> (index % 64) & 1U) != 0;
  }
  [[nodiscard]] constexpr reference operator[](size_t index) noexcept {
    HEADSTART_EXPECT(index < N, "a bitset has no such bit");
    return reference(words_[index / 64], index);
  }

  /// Sets all bits, or one. The latter throws out_of_range when it isn't there.
  constexpr bitset &set() noexcept {
    for (word &each : words_) {
      each = ~static_cast<word>(0);
    }
    return trim();
  }
  constexpr bitset &set(size_t index, bool value = true) {
    (*this)[checked(index)] = value;
    return *this;
  }
  constexpr bitset &reset() noexcept { return *this = bitset(); }
  constexpr bitset &reset(size_t index) { return set(index, false); }
  /// Turns all bits around, or one.
  constexpr bitset &flip() noexcept {
    for (word &each : words_) {
      each = ~each;
    }
    return trim();
  }
  constexpr bitset &flip(size_t index) {
    (*this)[checked(index)].flip();
    return *this;
  }

  constexpr bitset &operator&=(const bitset &other) noexcept {
    for (size_t i = 0; i < words; ++i) {
      words_[i] &= other.words_[i];
    }
    return *this;
  }
  constexpr bitset &operator|=(const bitset &other) noexcept {
    for (size_t i = 0; i < words; ++i) {
      words_[i] |= other.words_[i];
    }
    return *this;
  }
  constexpr bitset &operator^=(const bitset &other) noexcept {
    for (size_t i = 0; i < words; ++i) {
      words_[i] ^= other.words_[i];
    }
    return *this;
  }
  constexpr bitset &operator<<=(size_t places) noexcept {
    return *this = *this << places;
  }
  constexpr bitset &operator>>=(size_t places) noexcept {
    return *this = *this >> places;
  }
  [[nodiscard]] constexpr bitset operator~() const noexcept {
    bitset other = *this;
    return other.flip();
  }
  /// Moves each bit to a place with a higher number.
  [[nodiscard]] constexpr bitset operator<<(size_t places) const noexcept {
    bitset moved;
    const size_t far = places / 64;
    const size_t few = places % 64;
    if (far < words) {
      moved.words_[far] = words_[0] << few;
      for (size_t i = 1; i < words - far; ++i) {
        // Two steps, because no number can be moved by 64 places at once.
        moved.words_[far + i] =
            words_[i] << few | words_[i - 1] >> 1 >> (63 - few);
      }
    }
    return moved.trim();
  }
  /// Moves each bit to a place with a lower number.
  [[nodiscard]] constexpr bitset operator>>(size_t places) const noexcept {
    bitset moved;
    const size_t far = places / 64;
    const size_t few = places % 64;
    if (far < words) {
      const size_t left = words - far - 1;
      for (size_t i = 0; i < left; ++i) {
        moved.words_[i] = words_[far + i] >> few | words_[far + i + 1]
                                                       << 1 << (63 - few);
      }
      moved.words_[left] = words_[words - 1] >> few;
    }
    return moved;
  }

  [[nodiscard]] constexpr bool operator==(const bitset &other) const noexcept {
    // Without a way out it is one step for the processor's wide registers.
    word differences = 0;
    for (size_t i = 0; i < words; ++i) {
      differences |= words_[i] ^ other.words_[i];
    }
    return differences == 0;
  }
  [[nodiscard]] constexpr bool operator!=(const bitset &other) const noexcept {
    return !(*this == other);
  }

  /// The bits as a number. Throws overflow_error when one has no place in it.
  [[nodiscard]] constexpr unsigned long to_ulong() const {
    return number<unsigned long>();
  }
  [[nodiscard]] constexpr unsigned long long to_ullong() const {
    return number<unsigned long long>();
  }
  /// The bits as N characters, bit 0 at the end.
  template <class Char = char, class Traits = char_traits<Char>,
            class Alloc = allocator<Char>>
  [[nodiscard]] HEADSTART_CONSTEXPR20 basic_string<Char, Traits, Alloc>
  to_string(Char zero = Char('0'), Char one = Char('1')) const {
    basic_string<Char, Traits, Alloc> text(N, zero);
    for (size_t i = 0; i < N; ++i) {
      if ((*this)[N - 1 - i]) {
        text[i] = one;
      }
    }
    return text;
  }

  [[nodiscard]] friend constexpr bitset operator&(const bitset &a,
                                                  const bitset &b) noexcept {
    bitset both = a;
    return both &= b;
  }
  [[nodiscard]] friend constexpr bitset operator|(const bitset &a,
                                                  const bitset &b) noexcept {
    bitset both = a;
    return both |= b;
  }
  [[nodiscard]] friend constexpr bitset operator^(const bitset &a,
                                                  const bitset &b) noexcept {
    bitset both = a;
    return both ^= b;
  }

private:
  friend struct hash<bitset>;
  static constexpr size_t dynamic_length = static_cast<size_t>(-1);

  static constexpr size_t checked(size_t index) {
    if (index >= N) {
      detail::raise<out_of_range>("a bitset has no such bit");
    }
    return index;
  }
  constexpr bitset &trim() noexcept {
    words_[words - 1] &= used;
    return *this;
  }
  template <class Text, class Char>
  constexpr void read(Text text, Char zero, Char one) {
    using traits = typename Text::traits_type;
    const size_t length = text.size() < N ? text.size() : N;
    for (size_t i = 0; i < text.size(); ++i) {
      const bool is_one = traits::eq(text[i], one);
      if (!is_one && !traits::eq(text[i], zero)) {
        detail::raise<invalid_argument>("a bitset needs a text of 0 and 1");
      }
      if (i < length) {
        const size_t place = length - 1 - i;
        words_[place / 64] |= static_cast<word>(is_one) << (place % 64);
      }
    }
  }
  template <class Number> constexpr Number number() const {
    word lost = words_[0] & ~static_cast<word>(static_cast<Number>(-1));
    for (size_t i = 1; i < words; ++i) {
      lost |= words_[i];
    }
    if (lost != 0) {
      detail::raise<overflow_error>("the bits don't fit into the number");
    }
    return static_cast<Number>(words_[0]);
  }

  word words_[words] = {};
};

template <size_t N> struct hash<bitset<N>> {
  [[nodiscard]] constexpr size_t
  operator()(const bitset<N> &bits) const noexcept {
    return detail::hash_text(bits.words_, bitset<N>::words);
  }
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
