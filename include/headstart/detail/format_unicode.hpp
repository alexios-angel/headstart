#ifndef HEADSTART_DETAIL_FORMAT_UNICODE_HPP
#define HEADSTART_DETAIL_FORMAT_UNICODE_HPP

#include "char_traits.hpp"
#include "unicode_tables.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What format() has to know about the characters of Unicode.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// One character of a text. Where there is none, `code` is a single unit.
struct letter_read {
  unsigned code;
  int units;
  bool good;
};

/// A unit as a number without a sign.
template <class Char> constexpr unsigned unit_number(Char unit) noexcept {
  return static_cast<unsigned>(char_traits<Char>::to_int_type(unit));
}
template <class Char>
constexpr letter_read read_utf_8(const Char *at, const Char *end) noexcept {
  const unsigned unit = detail::unit_number(*at);
  if (unit < 0x80) {
    return {unit, 1, true};
  }
  const int more = unit < 0xe0 ? 1 : unit < 0xf0 ? 2 : 3;
  unsigned code = unit & (0x3fU >> static_cast<unsigned>(more));
  bool good = unit >= 0xc2 && unit < 0xf5 && end - at > more;
  for (int i = 1; i <= more && good; ++i) {
    const unsigned next = detail::unit_number(at[i]);
    good = (next & 0xc0U) == 0x80;
    code = (code << 6U) | (next & 0x3fU);
  }
  // Three units are for 2^11 and more, and four for 2^16 and more. The halves
  // of UTF-16 are no characters.
  good = good && code >> static_cast<unsigned>((5 * more) + 1) != 0 &&
         code >> 11U != 27 && code < 0x110000;
  return good ? letter_read{code, more + 1, true} : letter_read{unit, 1, false};
}
template <class Char>
constexpr letter_read read_utf_16(const Char *at, const Char *end) noexcept {
  const unsigned unit = detail::unit_number(*at);
  if (unit >> 11U != 27) {
    return {unit, 1, true};
  }
  const unsigned next =
      unit < 0xdc00 && end - at > 1 ? detail::unit_number(at[1]) : 0;
  if (next >> 10U != 55) {
    return {unit, 1, false};
  }
  return {0x10000 + ((unit - 0xd800) << 10U) + (next - 0xdc00), 2, true};
}
/// Reads the character that UTF-8, UTF-16 or UTF-32 has at a place. There must
/// be at least one unit.
template <class Char>
constexpr letter_read read_letter(const Char *at, const Char *end) noexcept {
  if constexpr (sizeof(Char) == 1) {
    return detail::read_utf_8(at, end);
  } else if constexpr (sizeof(Char) == 2) {
    return detail::read_utf_16(at, end);
  } else {
    const unsigned code = detail::unit_number(*at);
    return {code, 1, code >> 11U != 27 && code < 0x110000};
  }
}

/// What a character is in a cluster, which is what people take for one: a
/// letter with its accents, a flag, or a family of emoji. In the order of
/// tools/unicode_tables.py.
enum class cluster_part : unsigned char {
  other,
  control,
  extend, // an accent
  joiner,
  flag, // half of one
  prepend,
  spacing_mark,
  l, // These five are parts of a syllable in Korean.
  v,
  t,
  lv,
  lvt,
  picture,
  consonant, // In some scripts of India a linker joins two of them.
  linker,
  nonjoiner,
};

/// What format() has to know about a character.
struct letter_kind {
  cluster_part part;
  unsigned char width;
  bool is_printable;
  bool extends; ///< It changes how the character in front of it looks.
};
constexpr letter_kind find_letter_kind(unsigned code) noexcept {
  const size_t row = code >> 9U;
  const size_t last = letter_row_count - 1;
  const size_t at = (size_t{letter_rows[row < last ? row : last]} * 64) +
                    (size_t{code} / 16 % 32 * 2);
  // MSVC 14.29 takes a byte above 127 for a negative number in a constant.
  const size_t block = (size_t{letter_blocks[at]} & 0xffU) |
                       ((size_t{letter_blocks[at + 1]} & 0xffU) << 8U);
  const unsigned kind = letter_kinds[(block * 16) + (code % 16)];
  return {
      static_cast<cluster_part>(kind % 16),
      static_cast<unsigned char>((kind & 16U) != 0 ? 2 : 1),
      (kind & 32U) == 0,
      (kind & 64U) != 0,
  };
}

/// Finds where a cluster ends, by the rules of Unicode's Annex 29.
class cluster_reader {
public:
  /// Takes the next character, and says whether it belongs to the cluster of
  /// those before it. "\r\n" is one, too, but that is for who reads the text.
  constexpr bool joins(cluster_part next) noexcept {
    const bool joined = follows(next);
    half_flag_ = next == cluster_part::flag && !(joined && half_flag_);
    picture_ = after_picture(next);
    conjunct_ = after_consonant(next);
    last_ = next;
    return joined;
  }

private:
  enum state : unsigned char {
    nothing,
    with_picture,
    with_joiner,
    with_consonant,
    with_linker,
  };

  /// A joiner behind a picture and its accents joins it with the next one.
  [[nodiscard]] constexpr state
  after_picture(cluster_part next) const noexcept {
    if (next == cluster_part::picture) {
      return with_picture;
    }
    if (picture_ != with_picture) {
      return nothing;
    }
    const bool is_accent = next == cluster_part::extend ||
                           next == cluster_part::linker ||
                           next == cluster_part::nonjoiner;
    return next == cluster_part::joiner ? with_joiner
           : is_accent                  ? with_picture
                                        : nothing;
  }
  /// A linker does the same for two consonants.
  [[nodiscard]] constexpr state
  after_consonant(cluster_part next) const noexcept {
    if (next == cluster_part::consonant) {
      return with_consonant;
    }
    if (conjunct_ != nothing && next == cluster_part::linker) {
      return with_linker;
    }
    const bool is_accent =
        next == cluster_part::extend || next == cluster_part::joiner;
    return is_accent ? conjunct_ : nothing;
  }
  [[nodiscard]] constexpr bool follows(cluster_part next) const noexcept {
    using part = cluster_part;
    if (last_ == part::control || next == part::control) {
      return false;
    }
    switch (next) {
    case part::extend:
    case part::joiner:
    case part::spacing_mark:
    case part::linker:
    case part::nonjoiner:
      return true;
    case part::flag:
      return last_ == part::prepend || half_flag_;
    case part::picture:
      return last_ == part::prepend || picture_ == with_joiner;
    case part::consonant:
      return last_ == part::prepend || conjunct_ == with_linker;
    case part::l:
    case part::lv:
    case part::lvt:
      return last_ == part::prepend || last_ == part::l;
    case part::v:
      return last_ == part::prepend || last_ == part::l || last_ == part::lv ||
             last_ == part::v;
    case part::t:
      return last_ == part::prepend || (last_ >= part::v && last_ <= part::lvt);
    default:
      return last_ == part::prepend;
    }
  }

  cluster_part last_ = cluster_part::control;
  bool half_flag_ = false;
  state picture_ = nothing;
  state conjunct_ = nothing;
};

/// How much of a text goes into a field.
struct text_measure {
  size_t size;  ///< In units.
  size_t width; ///< In columns.
};
/// Measures the longest beginning of a text that isn't wider than `most`. The
/// first `simple` characters are known to be simple ones.
template <class Char>
constexpr text_measure measure_clusters(const Char *text, size_t size,
                                        size_t most, size_t simple) noexcept {
  text_measure all{simple, simple};
  cluster_reader clusters;
  const Char *at = text + simple;
  const Char *const end = text + size;
  for (bool after_return = false; at != end;) {
    const letter_read letter = detail::read_letter(at, end);
    const letter_kind kind =
        letter.good ? detail::find_letter_kind(letter.code)
                    : letter_kind{cluster_part::other, 1, false, false};
    const bool joined =
        clusters.joins(kind.part) || (after_return && letter.code == '\n');
    const size_t width = joined ? 0 : kind.width;
    if (most - all.width < width) {
      break;
    }
    all.width += width;
    after_return = letter.code == '\r';
    at += letter.units;
    all.size = static_cast<size_t>(at - text);
  }
  return all;
}
template <class Char>
constexpr text_measure measure_text(const Char *text, size_t size,
                                    size_t most) noexcept {
  // In ASCII every character is a cluster, but for "\r\n". One more than fits
  // is read, because it could belong to the last one.
  size_t simple = 0;
  while (simple < size && simple <= most && text[simple] > '\r' &&
         text[simple] <= '~') {
    ++simple;
  }
  if (simple > most) {
    return {most, most};
  }
  return simple == size ? text_measure{size, size}
                        : detail::measure_clusters(
                              text, size, most, simple == 0 ? 0 : simple - 1);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
