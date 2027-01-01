#ifndef HEADSTART_DETAIL_FORMAT_WRITE_HPP
#define HEADSTART_DETAIL_FORMAT_WRITE_HPP

#include "../charconv.hpp"
#include "format_args.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// How format() writes whole numbers, texts, characters and pointers. All of it
/// is a template only for the type of the characters.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Writes characters of ASCII, such as digits.
template <class Char>
constexpr void put_ascii(text_sink<Char> &to, const char *text, size_t count) {
  if constexpr (is_same_v<Char, char>) {
    to.append(text, count);
  } else {
    for (size_t i = 0; i < count; ++i) {
      to.push_back(static_cast<Char>(text[i]));
    }
  }
}
/// Writes the fill of a field so many times.
template <class Char>
constexpr void put_fill(text_sink<Char> &to, const format_spec<Char> &spec,
                        size_t count) {
  if (count == 0) {
    return;
  }
  if (spec.fill_size == 1) {
    to.append(count, spec.fill[0]);
    return;
  }
  for (; count != 0; --count) {
    to.append(spec.fill, spec.fill_size);
  }
}

/// How often the fill stands in front of an argument, and behind it.
struct gaps {
  size_t before;
  size_t behind;
};
template <class Char>
constexpr gaps split_gap(const format_spec<Char> &spec, size_t width,
                         char usual_align) noexcept {
  const auto wanted = static_cast<size_t>(spec.width);
  const size_t all = wanted > width ? wanted - width : 0;
  const char align = spec.align != 0 ? spec.align : usual_align;
  const size_t before = align == '<' ? 0 : align == '>' ? all : all / 2;
  return {before, all - before};
}

/// The pieces of a number: "-0x", digits, zeros that nobody needs to keep in
/// memory, and "e+10".
struct number_pieces {
  char prefix[4]{};
  size_t prefix_size = 0;
  const char *digits = nullptr;
  size_t count = 0;
  size_t zeros = 0;
  const char *tail = nullptr;
  size_t tail_size = 0;

  constexpr void add_prefix(char letter) noexcept {
    prefix[prefix_size++] = letter;
  }
  constexpr void add_sign(bool negative, char sign) noexcept {
    if (negative) {
      add_prefix('-');
    } else if (sign == '+' || sign == ' ') {
      add_prefix(sign);
    }
  }
};
/// Writes them into a field. Zeros can fill it from behind the prefix.
template <class Char>
constexpr void put_pieces(text_sink<Char> &to, const number_pieces &number,
                          const format_spec<Char> &spec, bool zeros) {
  const gaps around = detail::split_gap(
      spec, number.prefix_size + number.count + number.zeros + number.tail_size,
      '>');
  const bool filled = zeros && spec.align == 0;
  detail::put_fill(to, spec, filled ? 0 : around.before);
  for (size_t i = 0; i < number.prefix_size; ++i) {
    to.push_back(static_cast<Char>(number.prefix[i]));
  }
  to.append(filled ? around.before : 0, static_cast<Char>('0'));
  detail::put_ascii(to, number.digits, number.count);
  to.append(number.zeros, static_cast<Char>('0'));
  detail::put_ascii(to, number.tail, number.tail_size);
  detail::put_fill(to, spec, around.behind);
}

/// The letter behind the \\ of an escape that has only one, or 0.
constexpr char simple_escape(unsigned code, char quote) noexcept {
  switch (code) {
  case '\t':
    return 't';
  case '\n':
    return 'n';
  case '\r':
    return 'r';
  case '\\':
    return '\\';
  default:
    return code == static_cast<unsigned char>(quote) ? quote : '\0';
  }
}

/// How wide a text in a field may be.
template <class Char>
constexpr size_t text_limit(const format_spec<Char> &spec) noexcept {
  return spec.precision < 0 ? ~size_t{0} : static_cast<size_t>(spec.precision);
}

constexpr void make_upper(char *first, const char *last) noexcept {
  for (; first != last; ++first) {
    if (*first >= 'a') {
      *first = static_cast<char>(*first - 'a' + 'A');
    }
  }
}

/// A whole number from a box.
struct unboxed_number {
  uint64 size;
  bool negative;
};
template <class Context>
constexpr unboxed_number unbox_whole(arg_kind kind,
                                     const boxed<Context> &box) noexcept {
  const bool negative =
      (kind == arg_kind::whole || kind == arg_kind::long_whole) &&
      static_cast<long long>(box.number) < 0;
  return {negative ? 0 - box.number : box.number, negative};
}
/// Writes a whole number for "{}".
template <class Char>
constexpr void put_plain_whole(text_sink<Char> &to, unboxed_number number) {
  constexpr size_t most = 21;
  // Without a minus, the first digit replaces the one that is there.
  if constexpr (is_same_v<Char, char>) {
    if (to.has_room(most)) {
      char *const place = to.next_place();
      *place = '-';
      const char *const end =
          detail::write_number(place + (number.negative ? 1 : 0), number.size);
      to.use(static_cast<size_t>(end - place));
      return;
    }
  }
  char digits[most]{'-'};
  const char *const end =
      detail::write_number(digits + (number.negative ? 1 : 0), number.size);
  detail::put_ascii(to, digits, static_cast<size_t>(end - digits));
}

/// Writes a whole number with digits.
template <class Char, class Number>
constexpr void put_digits(text_sink<Char> &to, Number size, bool negative,
                          const format_spec<Char> &spec) {
  number_pieces number;
  number.add_sign(negative, spec.sign);
  char digits[8 * sizeof(Number)] HEADSTART_NO_VALUES;
  char *const last = digits + sizeof(digits);
  const char *end = nullptr;
  switch (spec.type) {
  case 'b':
  case 'B':
    end = detail::write_bits<1>(digits, last, size, false).ptr;
    break;
  case 'o':
    end = detail::write_bits<3>(digits, last, size, false).ptr;
    break;
  case 'x':
  case 'X':
    end = detail::write_hex(digits, size);
    break;
  default:
    end = detail::write_number(digits, size);
  }
  if (spec.type == 'X') {
    detail::make_upper(digits, end);
  }
  if (spec.alternate && spec.type != 0 && spec.type != 'd' &&
      (spec.type != 'o' || size != 0)) {
    number.add_prefix('0');
    if (spec.type != 'o') {
      number.add_prefix(spec.type);
    }
  }
  number.digits = digits;
  number.count = static_cast<size_t>(end - digits);
  detail::put_pieces(to, number, spec, spec.zeros);
}

/// Gives a text to `to` as "{:?}" has it: in quotes, and with an escape for
/// each character that nobody could see.
template <class Char, class To>
constexpr void escape_text(To &to, const Char *text, size_t size, char quote) {
  const auto add_code = [&to](char letter, unsigned code) {
    char escape[12]{'\\', letter, '{'};
    char *const end = detail::write_hex(escape + 3, code);
    *end = '}';
    to.add_ascii(escape, static_cast<size_t>(end - escape) + 1);
  };
  to.add_ascii(&quote, 1);
  const Char *const end = text + size;
  for (bool escaped = true; text != end;) {
    const letter_read letter = detail::read_letter(text, end);
    const bool is_ascii = letter.code < 0x7f && letter.code >= ' ';
    const letter_kind kind =
        !letter.good || is_ascii
            ? letter_kind{cluster_part::other, 1, true, false}
            : detail::find_letter_kind(letter.code);
    const char simple = detail::simple_escape(letter.code, quote);
    if (!letter.good) {
      add_code('x', letter.code);
    } else if (simple != 0) {
      const char escape[]{'\\', simple};
      to.add_ascii(escape, 2);
    } else if (!kind.is_printable || (kind.extends && escaped)) {
      add_code('u', letter.code);
    } else {
      to.add_letter(text, static_cast<size_t>(letter.units), kind);
    }
    escaped = !letter.good || simple != 0 || !kind.is_printable ||
              (kind.extends && escaped);
    text += letter.units;
  }
  to.add_ascii(&quote, 1);
}
/// Writes an escaped text, or only its first units.
template <class Char> struct escape_writer {
  text_sink<Char> &to;
  size_t left;

  constexpr void add_ascii(const char *text, size_t count) {
    count = count < left ? count : left;
    left -= count;
    detail::put_ascii(to, text, count);
  }
  constexpr void add_letter(const Char *text, size_t count,
                            const letter_kind & /*kind*/) {
    count = count < left ? count : left;
    left -= count;
    to.append(text, count);
  }
};
/// Finds how much of an escaped text isn't wider than `most`.
struct escape_measure {
  text_measure all{0, 0};
  size_t most;
  cluster_reader clusters;
  bool is_full = false;

  constexpr explicit escape_measure(size_t limit) noexcept : most(limit) {}

  constexpr void add_ascii(const char * /*text*/, size_t count) noexcept {
    clusters.joins(cluster_part::control); // No cluster goes on behind it.
    for (; count != 0; --count) {
      add(1, 1);
    }
  }
  template <class Char>
  constexpr void add_letter(const Char * /*text*/, size_t count,
                            const letter_kind &kind) noexcept {
    add(count, clusters.joins(kind.part) ? 0 : kind.width);
  }

private:
  constexpr void add(size_t units, size_t width) noexcept {
    is_full = is_full || most - all.width < width;
    if (!is_full) {
      all.size += units;
      all.width += width;
    }
  }
};
/// Writes an escaped text into a field.
template <class Char>
constexpr void put_escaped(text_sink<Char> &to, const Char *text, size_t size,
                           char quote, const format_spec<Char> &spec) {
  if (spec.width == 0 && spec.precision < 0) {
    escape_writer<Char> all{to, ~size_t{0}};
    detail::escape_text(all, text, size, quote);
    return;
  }
  escape_measure measure(detail::text_limit(spec));
  detail::escape_text(measure, text, size, quote);
  const gaps around = detail::split_gap(spec, measure.all.width, '<');
  detail::put_fill(to, spec, around.before);
  escape_writer<Char> first{to, measure.all.size};
  detail::escape_text(first, text, size, quote);
  detail::put_fill(to, spec, around.behind);
}

/// Writes a text into a field.
template <class Char>
constexpr void put_text(text_sink<Char> &to, const Char *text, size_t size,
                        const format_spec<Char> &spec) {
  if (spec.type == '?') {
    detail::put_escaped(to, text, size, '"', spec);
    return;
  }
  if (spec.width == 0 && spec.precision < 0) {
    to.append(text, size);
    return;
  }
  const text_measure all =
      detail::measure_text(text, size, detail::text_limit(spec));
  const gaps around = detail::split_gap(spec, all.width, '<');
  detail::put_fill(to, spec, around.before);
  to.append(text, all.size);
  detail::put_fill(to, spec, around.behind);
}
template <class Char>
constexpr void put_bool(text_sink<Char> &to, bool value,
                        const format_spec<Char> &spec) {
  constexpr Char words[]{'f', 'a', 'l', 's', 'e', 't', 'r', 'u', 'e'};
  detail::put_text(to, words + (value ? 5 : 0), value ? 4 : 5, spec);
}
template <class Char>
constexpr void put_letter(text_sink<Char> &to, Char letter,
                          const format_spec<Char> &spec) {
  if (spec.type == '?') {
    detail::put_escaped(to, &letter, 1, '\'', spec);
  } else {
    detail::put_text(to, &letter, 1, spec);
  }
}

/// Writes a whole number: as the character that has it, if the field asks for
/// that, or with digits. A character goes to the left and takes no sign, as
/// other libraries have it.
template <class Char, class Number>
constexpr void put_whole(text_sink<Char> &to, Number size, bool negative,
                         const format_spec<Char> &spec) {
  if (spec.type != 'c') {
    detail::put_digits(to, size, negative, spec);
    return;
  }
  constexpr auto largest =
      (Number{1} << (8 * sizeof(Char) - (has_sign<Char> ? 1 : 0))) - 1;
  constexpr Number smallest = has_sign<Char> ? largest + 1 : 0;
  if (size > (negative ? smallest : largest)) {
    detail::this_number_is_no_character(0);
  }
  detail::put_letter(to, static_cast<Char>(negative ? 0 - size : size), spec);
}

template <class Char>
constexpr void put_pointer(text_sink<Char> &to, const void *pointer,
                           const format_spec<Char> &spec) {
  format_spec<Char> as_number = spec;
  as_number.type = spec.type == 'P' ? 'X' : 'x';
  as_number.alternate = true;
  // A constant knows which number a pointer is only if it is null.
  const size_t number =
      pointer == nullptr ? 0 : detail::raw_bits<size_t>(pointer);
  detail::put_digits(to, uint64{number}, false, as_number);
}

/// Writes an argument of any kind but `object`.
template <class Context>
constexpr void put_value(text_sink<typename Context::char_type> &to,
                         arg_kind kind, const boxed<Context> &box,
                         const format_spec<typename Context::char_type> &spec) {
  using letter = typename Context::char_type;
  const bool as_text = spec.type == 0 || spec.type == 's' || spec.type == 'c' ||
                       spec.type == '?';
  switch (kind) {
  case arg_kind::boolean:
  case arg_kind::letter:
    if (!as_text) {
      detail::put_digits(to, box.number, false, spec);
    } else if (kind == arg_kind::letter) {
      detail::put_letter(to, static_cast<letter>(box.number), spec);
    } else {
      detail::put_bool(to, box.number != 0, spec);
    }
    return;
  case arg_kind::whole:
  case arg_kind::natural:
  case arg_kind::long_whole:
  case arg_kind::long_natural: {
    const unboxed_number number = detail::unbox_whole(kind, box);
    detail::put_whole(to, number.size, number.negative, spec);
    return;
  }
  case arg_kind::small_real:
  case arg_kind::real:
    box.real.write(to, box, spec);
    return;
  case arg_kind::long_real:
    box.long_real.write(to, box, spec);
    return;
  case arg_kind::c_text:
    HEADSTART_EXPECT(box.text.data != nullptr, "format() gets a null text");
    detail::put_text(to, box.text.data,
                     char_traits<letter>::length(box.text.data), spec);
    return;
  case arg_kind::text:
    detail::put_text(to, box.text.data, box.text.size, spec);
    return;
  case arg_kind::pointer:
    detail::put_pointer(to, box.pointer, spec);
    return;
  default:
    detail::an_argument_is_missing(0);
  }
}

/// The width or the precision that an argument says.
template <class Context>
constexpr int take_amount(const basic_format_args<Context> &args, int from) {
  const auto id = static_cast<size_t>(from);
  const arg_kind kind = format_access::kind(args, id);
  if (kind == arg_kind::none) {
    detail::an_argument_is_missing(0);
  }
  if (!detail::holds_whole(kind)) {
    detail::a_width_must_be_a_whole_number(0);
  }
  const unboxed_number amount =
      detail::unbox_whole(kind, format_access::box(args, id));
  if (amount.negative) {
    detail::a_width_must_not_be_negative(0);
  }
  if (amount.size > 2147483647) {
    detail::a_number_is_too_large(0);
  }
  return static_cast<int>(amount.size);
}
template <class Context>
constexpr void take_amounts(format_spec<typename Context::char_type> &spec,
                            const basic_format_args<Context> &args) {
  if (spec.width_from >= 0) {
    spec.width = detail::take_amount(args, spec.width_from);
  }
  if (spec.precision_from >= 0) {
    spec.precision = detail::take_amount(args, spec.precision_from);
  }
}

/// Writes the text of format() and its arguments.
template <class Char> class field_writer {
  using context = sink_context<Char>;

public:
  constexpr field_writer(text_sink<Char> &to,
                         basic_format_args<context> args) noexcept
      : to_(to), args_(args) {}

  constexpr void add_text(const Char *first, const Char *last) {
    to_.append(first, static_cast<size_t>(last - first));
  }
  constexpr void add_field(size_t id, basic_format_parse_context<Char> &from) {
    const arg_kind kind = format_access::kind(args_, id);
    if (kind == arg_kind::none) {
      detail::an_argument_is_missing(0);
    }
    const boxed<context> &box = format_access::box(args_, id);
    if (kind == arg_kind::object) {
      // NOLINTNEXTLINE(misc-const-correctness): the formatter changes it.
      context to = format_access::context(
          back_insert_iterator<text_sink<Char>>(to_), args_);
      box.object->run(*box.object, from, to);
      return;
    }
    if (detail::holds_whole(kind) && from.begin() != from.end() &&
        *from.begin() == '}') {
      detail::put_plain_whole(to_, detail::unbox_whole(kind, box));
      return;
    }
    format_spec<Char> spec;
    text_reader<Char>(from).read_spec(kind, spec);
    detail::take_amounts(spec, args_);
    detail::put_value(to_, kind, box, spec);
  }

private:
  text_sink<Char> &to_;
  basic_format_args<context> args_;
};
template <class Char>
constexpr void write_fields(text_sink<Char> &to, basic_string_view<Char> text,
                            basic_format_args<sink_context<Char>> args) {
  // Whether there is an argument, each field asks for itself.
  basic_format_parse_context<Char> from(text, ~size_t{0});
  field_writer<Char> fields(to, args);
  text_reader<Char>(from).read_all(fields);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
