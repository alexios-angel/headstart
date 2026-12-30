#ifndef HEADSTART_DETAIL_CHAR_SET_HPP
#define HEADSTART_DETAIL_CHAR_SET_HPP

#include "bits.hpp"
#include "char_traits.hpp"
#include "rows.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A few characters, among which others are looked up.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

template <class Traits, class Char, class = void> struct char_set {
  /// Whether there are only 256 characters, so that each one has a bit.
  static constexpr bool has_bits = false;
  const Char *chars;
  size_t count;

  constexpr char_set(const Char *from, size_t size) noexcept
      : chars(from), count(size) {}
  [[nodiscard]] constexpr bool has(Char c) const noexcept {
    return Traits::find(chars, count, c) != nullptr;
  }
};
/// One bit for each of 256 characters, so that the answer takes one step.
template <class Char>
struct char_set<char_traits<Char>, Char, enable_if_t<sizeof(Char) == 1>> {
  static constexpr bool has_bits = true;
  uint64 bits[4] = {};

  constexpr char_set(const Char *from, size_t size) noexcept {
    for (size_t i = 0; i < size; ++i) {
      const auto c = static_cast<unsigned char>(from[i]);
      bits[c / 64] |= uint64{1} << (c % 64U);
    }
  }
  [[nodiscard]] constexpr bool has(Char c) const noexcept {
    const auto number = static_cast<unsigned char>(c);
    return (bits[number / 64] >> (number % 64U) & 1U) != 0;
  }
};

/// The first character from one place to another that is in a set, or that
/// isn't. If there is none, the second place.
template <bool Wanted, class Set, class Char>
constexpr size_t walk_in_set(const Char *text, size_t from, size_t end,
                             const Set &set) noexcept {
  while (from < end && set.has(text[from]) != Wanted) {
    ++from;
  }
  return from;
}

#if HEADSTART_ROWS
/// The same set as runs of characters that follow each other, such as those
/// from a to z. A row of characters is in a run or isn't in two steps.
class char_runs {
public:
  explicit char_runs(const uint64 (&bits)[4]) noexcept {
    for (unsigned at = next(bits, 0, 0); at < 256;) {
      const unsigned end = next(bits, at, ~uint64{0});
      if (count_ == most) {
        fits_ = false;
        return;
      }
      first_[count_] = detail::fill_row(static_cast<unsigned char>(at));
      more_[count_] =
          detail::fill_row(static_cast<unsigned char>(end - at - 1));
      ++count_;
      at = next(bits, end, 0);
    }
    fits_ = count_ != 0;
  }
  /// Whether there are neither too many runs nor none.
  [[nodiscard]] bool fits() const noexcept { return fits_; }

  /// Leaves out 16 characters at a time as long as none of them is in the set,
  /// or as long as all of them are. Says how many characters it left out.
  template <bool Wanted, class Char>
  [[nodiscard]] size_t skip(const Char *text, size_t size) const noexcept {
    size_t at = 0;
    for (; size - at >= sizeof(line); at += sizeof(line)) {
      line letters;
      detail::copy_bytes(&letters, text + at, sizeof(line));
      auto found = letters - first_[0] <= more_[0];
      for (int i = 1; i < count_; ++i) {
        found |= letters - first_[i] <= more_[i];
      }
      if (detail::has_bits(Wanted ? found : ~found)) {
        break;
      }
    }
    return at;
  }

private:
  using line = row<unsigned char>::type;
  static constexpr int most = 8;

  /// The next character that is in the set, or that isn't if all bits are
  /// turned over. 256 stands for none.
  static unsigned next(const uint64 (&bits)[4], unsigned from,
                       uint64 turned) noexcept {
    for (; from < 256; from = (from | 63U) + 1) {
      const uint64 rest = (bits[from / 64] ^ turned) >> (from % 64);
      if (rest != 0) {
        return from + static_cast<unsigned>(__builtin_ctzll(rest));
      }
    }
    return 256;
  }

  line first_[most];
  line more_[most];
  int count_ = 0;
  bool fits_ = true;
};
/// Where a search in a long text has to go on one character after another.
template <bool Wanted, class Set, class Char>
size_t skip_in_set(const Char *text, size_t from, size_t size,
                   const Set &set) noexcept {
  // Runs take a while to make, and most searches end soon.
  const size_t soon = from + 64;
  from = detail::walk_in_set<Wanted>(text, from, soon, set);
  if (from != soon) {
    return from;
  }
  const char_runs runs(set.bits);
  return runs.fits()
             ? from + runs.template skip<Wanted>(text + from, size - from)
             : from;
}
#endif

/// The first character that is in a set, or the first one that isn't.
template <bool Wanted, class Set, class Char>
constexpr size_t find_in_set(const Char *text, size_t size, size_t from,
                             const Set &set) noexcept {
#if HEADSTART_ROWS
  if constexpr (Set::has_bits) {
    if (!__builtin_is_constant_evaluated() && from < size &&
        size - from > 128) {
      from = detail::skip_in_set<Wanted>(text, from, size, set);
    }
  }
#endif
  from = detail::walk_in_set<Wanted>(text, from, size, set);
  return from < size ? from : static_cast<size_t>(-1);
}
template <bool Wanted, class Set, class Char>
constexpr size_t find_last_in_set(const Char *text, size_t size, size_t from,
                                  const Set &set) noexcept {
  for (size_t i = from < size ? from + 1 : size; i > 0; --i) {
    if (set.has(text[i - 1]) == Wanted) {
      return i - 1;
    }
  }
  return static_cast<size_t>(-1);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
