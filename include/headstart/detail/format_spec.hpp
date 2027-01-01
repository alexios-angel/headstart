#ifndef HEADSTART_DETAIL_FORMAT_SPEC_HPP
#define HEADSTART_DETAIL_FORMAT_SPEC_HPP

#include "../string_view.hpp"
#include "format_unicode.hpp"
#include "raise.hpp"
#include "stdexcept.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// How the text of format() is read, and what its braces may say: "{0:>8.3f}".

namespace headstart {
inline namespace HEADSTART_ABI {

/// What format() throws if its text doesn't fit its arguments, and it could not
/// know that before the program runs.
class HEADSTART_ONE_PER_PROGRAM format_error : public runtime_error {
public:
  using runtime_error::runtime_error;
  // NOLINTNEXTLINE(modernize-use-equals-default): GCC before 13 needs a body.
  HEADSTART_CONSTEXPR20 ~format_error() override {}
};

template <class Char> class basic_format_parse_context;
template <class Char, class Traits, class Alloc> class basic_string;

namespace detail {

// What can be wrong with a text for format(). A constant can't call these
// functions, so a compiler that finds a mistake says the name of one of them.
// That is why they aren't constexpr in C++26 either, where a constant can
// throw: GCC 16 only says the type of what was thrown. The number is the place
// in the text where it was found, from 1.
#define HEADSTART_MISTAKE(name, text)                                          \
  [[noreturn]] HEADSTART_COLD inline void name(size_t /*place*/) {             \
    detail::raise<format_error>(text);                                         \
  }
HEADSTART_MISTAKE(a_field_has_no_end, "a { has no }")
HEADSTART_MISTAKE(a_brace_stands_alone, "a } stands alone: }} writes one")
HEADSTART_MISTAKE(an_argument_is_missing,
                  "a field asks for an argument that isn't there")
HEADSTART_MISTAKE(only_some_fields_have_numbers,
                  "some fields say the number of their argument, others don't")
HEADSTART_MISTAKE(a_number_is_too_large, "a number is too large")
HEADSTART_MISTAKE(the_fill_is_no_character,
                  "neither { nor a part of a character can fill a field")
HEADSTART_MISTAKE(this_letter_is_for_other_arguments,
                  "no argument of this type is written as its field says")
HEADSTART_MISTAKE(only_numbers_take_a_sign_or_zeros,
                  "+, -, #, 0, L and a space are for numbers")
HEADSTART_MISTAKE(only_texts_and_fractions_take_a_precision,
                  "only a text or a floating-point number has a precision")
HEADSTART_MISTAKE(a_precision_has_no_digits,
                  "a precision has no digits behind its point")
HEADSTART_MISTAKE(a_width_must_be_a_whole_number,
                  "the argument for a width or a precision is no whole number")
HEADSTART_MISTAKE(a_width_must_not_be_negative,
                  "the argument for a width or a precision is negative")
HEADSTART_MISTAKE(this_number_is_no_character,
                  "a number is written as a character that there isn't")
#undef HEADSTART_MISTAKE
using mistake = void (*)(size_t place);

/// What an argument is, as far as the text in its braces cares. It has to fit
/// into 4 bits.
enum class arg_kind : unsigned char {
  none,
  boolean,
  letter,
  whole, // int
  natural,
  long_whole,
  long_natural,
  small_real, // float
  real,
  long_real,
  c_text,
  text,
  pointer,
  object, // of a type that only its formatter knows
  many,   // In place of the first kind: there are more than 16.
};
constexpr bool holds_whole(arg_kind kind) noexcept {
  return kind > arg_kind::letter && kind < arg_kind::small_real;
}
constexpr bool holds_real(arg_kind kind) noexcept {
  return kind >= arg_kind::small_real && kind <= arg_kind::long_real;
}
constexpr bool holds_text(arg_kind kind) noexcept {
  return kind == arg_kind::c_text || kind == arg_kind::text;
}

template <class T> struct drop_const {
  using type = T;
};
template <class T> struct drop_const<const T> {
  using type = T;
};
template <class T> using without_const = typename drop_const<T>::type;

template <class T, class Char> inline constexpr bool is_text_of = false;
template <class Char, class Traits>
inline constexpr bool is_text_of<basic_string_view<Char, Traits>, Char> = true;
template <class Char, class Traits, class Alloc>
inline constexpr bool is_text_of<basic_string<Char, Traits, Alloc>, Char> =
    true;

template <class T> constexpr arg_kind kind_of_whole() noexcept {
  if constexpr (sizeof(T) > sizeof(int)) {
    return has_sign<T> ? arg_kind::long_whole : arg_kind::long_natural;
  } else {
    return has_sign<T> ? arg_kind::whole : arg_kind::natural;
  }
}
/// What an argument of a type without const is.
template <class T, class Char> constexpr arg_kind kind_of_bare() noexcept {
  using plain = decay_t<T>;
  if constexpr (is_same_v<T, bool>) {
    return arg_kind::boolean;
  } else if constexpr (is_same_v<T, char> || is_same_v<T, Char>) {
    return arg_kind::letter;
  } else if constexpr (is_integer<T> && !is_character<T> && sizeof(T) <= 8) {
    return detail::kind_of_whole<T>();
  } else if constexpr (is_same_v<T, float>) {
    return arg_kind::small_real;
  } else if constexpr (is_same_v<T, double>) {
    return arg_kind::real;
  } else if constexpr (is_same_v<T, long double>) {
    return arg_kind::long_real;
  } else if constexpr (is_same_v<plain, Char *> ||
                       is_same_v<plain, const Char *>) {
    return arg_kind::c_text;
  } else if constexpr (is_text_of<T, Char>) {
    return arg_kind::text;
  } else if constexpr (is_same_v<T, nullptr_t> || is_same_v<T, void *> ||
                       is_same_v<T, const void *>) {
    return arg_kind::pointer;
  } else {
    return arg_kind::object;
  }
}
/// What an argument of a type is, for a text of these characters.
template <class T, class Char> constexpr arg_kind kind_of() noexcept {
  if constexpr (is_same_v<Char, char> || is_same_v<Char, wchar_t>) {
    return detail::kind_of_bare<without_const<T>, Char>();
  } else {
    return arg_kind::object; // Nobody writes text of other characters yet.
  }
}

/// The kinds of all arguments of a call, 16 of them in each number.
struct arg_kinds {
  const uint64 *row;
  size_t count;

  constexpr arg_kind operator[](size_t i) const noexcept {
    return static_cast<arg_kind>((row[i / 16] >> (4 * (i % 16))) & 15U);
  }
};

/// What the text in the braces asks for. 0 stands for what isn't there.
template <class Char> struct format_spec {
  /// One character, which is up to four units of UTF-8.
  Char fill[4 / sizeof(Char)]{' '};
  unsigned char fill_size = 1;
  char align = 0; ///< '<', '>' or '^'
  char sign = 0;  ///< '+', '-' or ' '
  char type = 0;  ///< The last letter.
  bool alternate = false;
  bool zeros = false;
  int width = 0;
  int precision = -1;
  /// The arguments that say the width and the precision, or -1.
  int width_from = -1;
  int precision_from = -1;
};

/// What can stand behind the width of something that has parts.
struct frame_letters {
  bool bare;          ///< "n": it can go without brackets.
  bool pair;          ///< "m": it is a pair, or its parts are.
  bool text;          ///< "s" and "?s": its parts are the letters of a text.
  bool field_of_part; ///< A colon, and then what a field says about each part.
};

/// A bit for each letter that a field can end with.
constexpr uint64 letter_bit(char letter) noexcept {
  return uint64{1} << static_cast<unsigned>(letter - '?');
}
constexpr uint64 letter_bits(const char *letters) noexcept {
  uint64 bits = 0;
  for (; *letters != 0; ++letters) {
    bits |= detail::letter_bit(*letters);
  }
  return bits;
}
/// Those that write a number with digits.
inline constexpr uint64 whole_letters = detail::letter_bits("bBdoxX");

template <class Char> class text_reader;

} // namespace detail

/// What a formatter's parse() reads: the text from its own part to the end, and
/// which argument is next.
template <class Char> class basic_format_parse_context {
public:
  using char_type = Char;
  using const_iterator = typename basic_string_view<Char>::const_iterator;
  using iterator = const_iterator;

  constexpr explicit basic_format_parse_context(basic_string_view<Char> text,
                                                size_t count = 0) noexcept
      : first_(text.data()), begin_(first_), end_(first_ + text.size()),
        count_(count) {}
  basic_format_parse_context(const basic_format_parse_context &) = delete;
  basic_format_parse_context &
  operator=(const basic_format_parse_context &) = delete;

  [[nodiscard]] constexpr const_iterator begin() const noexcept {
    return begin_;
  }
  [[nodiscard]] constexpr const_iterator end() const noexcept { return end_; }
  constexpr void advance_to(const_iterator it) { begin_ = it; }

  /// The number of the next argument, for a field that doesn't say one.
  constexpr size_t next_arg_id() {
    need(counting_ != numbers, detail::only_some_fields_have_numbers);
    counting_ = in_order;
    check(next_);
    return next_++;
  }
  /// Takes the number of an argument that the text says.
  constexpr void check_arg_id(size_t id) {
    need(counting_ != in_order, detail::only_some_fields_have_numbers);
    counting_ = numbers;
    check(id);
  }

  /// Says while compiling whether an argument is of one of these types.
  template <class... Types>
  constexpr void check_dynamic_spec(size_t id) noexcept {
    static_assert(
        sizeof...(Types) != 0 &&
            (detail::is_one_of<Types, bool, Char, int, unsigned, long long,
                               unsigned long long, float, double, long double,
                               const Char *, basic_string_view<Char>,
                               const void *> &&
             ...),
        "check_dynamic_spec() is for the types that an argument can have: int "
        "for a short, for example, and string_view for a string");
    check_kinds(id,
                ((1U << static_cast<unsigned>(detail::kind_of<Types, Char>())) |
                 ... | 0U));
  }
  constexpr void check_dynamic_spec_integral(size_t id) noexcept {
    check_dynamic_spec<int, unsigned, long long, unsigned long long>(id);
  }
  constexpr void check_dynamic_spec_string(size_t id) noexcept {
    check_dynamic_spec<const Char *, basic_string_view<Char>>(id);
  }

private:
  template <class> friend class detail::text_reader;
  enum way : unsigned char { unknown, in_order, numbers };

  constexpr void need(bool good, detail::mistake what) const {
    if (!good) {
      what(static_cast<size_t>(begin_ - first_) + 1);
    }
  }
  /// While the program runs, a missing argument is seen only when it is used.
  constexpr void check(size_t id) const {
    if (__builtin_is_constant_evaluated()) {
      need(id < count_, detail::an_argument_is_missing);
    }
  }
  constexpr void check_kinds(size_t id, unsigned good) const noexcept {
    if (__builtin_is_constant_evaluated() && kinds_ != nullptr) {
      need(id < count_, detail::an_argument_is_missing);
      need((good >> static_cast<unsigned>((*kinds_)[id])) % 2 != 0,
           detail::a_width_must_be_a_whole_number);
    }
  }

  const Char *first_;
  const Char *begin_;
  const Char *end_;
  size_t count_;
  const detail::arg_kinds *kinds_ = nullptr; ///< Only while compiling.
  size_t next_ = 0;
  way counting_ = unknown;
};
using format_parse_context = basic_format_parse_context<char>;
using wformat_parse_context = basic_format_parse_context<wchar_t>;

namespace detail {

/// Reads the text of format(), for all types but those of users.
template <class Char> class text_reader {
public:
  constexpr explicit text_reader(
      basic_format_parse_context<Char> &context) noexcept
      : context_(context), at_(context.begin_), end_(context.end_) {}

  /// Tells a context which arguments there are.
  static constexpr void tell(basic_format_parse_context<Char> &context,
                             const arg_kinds &known) noexcept {
    context.kinds_ = &known;
  }

  /// Gives each piece of the text to `to`, and each field with the number of
  /// its argument. What is behind the number is read there.
  template <class Fields> constexpr void read_all(Fields &to) {
    for (;;) {
      const Char *const start = at_;
      while (at_ != end_ && *at_ != '{' && *at_ != '}') {
        ++at_;
      }
      if (at_ == end_) {
        to.add_text(start, at_);
        return;
      }
      const Char brace = *at_;
      if (end_ - at_ > 1 && at_[1] == brace) {
        to.add_text(start, at_ + 1); // one of the two
        at_ += 2;
      } else {
        to.add_text(start, at_);
        need(brace == '{', a_brace_stands_alone);
        ++at_;
        read_field(to);
      }
    }
  }

  /// Reads what stands behind the colon of a field into a spec that is still
  /// empty.
  constexpr void read_spec(arg_kind kind, format_spec<Char> &spec) {
    if (at_ != end_ && *at_ != '}') {
      read_fill(spec);
      if (at_ != end_ && (*at_ == '+' || *at_ == '-' || *at_ == ' ')) {
        spec.sign = static_cast<char>(*at_++);
      }
      spec.alternate = take('#');
      spec.zeros = take('0');
      if (at_ != end_ && *at_ != '0') {
        read_amount(spec.width, spec.width_from);
      }
      if (take('.')) {
        need(read_amount(spec.precision, spec.precision_from),
             a_precision_has_no_digits);
      }
      const bool local = take('L');
      spec.type = read_type(kind);
      check(spec, kind, local);
    }
    context_.begin_ = at_;
  }

  /// Reads what a field says about a range or a tuple as a whole: the fill, the
  /// align, the width and a letter. Gives whether it goes without brackets.
  constexpr bool read_frame(format_spec<Char> &spec, frame_letters known) {
    bool bare = false;
    if (at_ != end_ && *at_ != '}' && *at_ != ':') {
      read_fill(spec);
      if (at_ != end_ && *at_ != '0') {
        read_amount(spec.width, spec.width_from);
      }
      bare = known.bare && take('n');
      spec.type = read_frame_type(known, bare);
    }
    const bool is_text = spec.type == 's' || spec.type == '?';
    need(at_ == end_ || *at_ == '}' ||
             (*at_ == ':' && known.field_of_part && !is_text),
         this_letter_is_for_other_arguments);
    context_.begin_ = at_;
    return bare;
  }

private:
  constexpr void need(bool good, mistake what) const {
    if (!good) {
      what(static_cast<size_t>(at_ - context_.first_) + 1);
    }
  }
  [[nodiscard]] constexpr bool has_digit() const {
    return at_ != end_ && *at_ >= '0' && *at_ <= '9';
  }
  constexpr bool take(char letter) {
    const bool found = at_ != end_ && *at_ == letter;
    at_ += found ? 1 : 0;
    return found;
  }

  template <class Fields> constexpr void read_field(Fields &to) {
    const size_t id = read_id();
    need(take(':') || (at_ != end_ && *at_ == '}'), a_field_has_no_end);
    context_.begin_ = at_;
    to.add_field(id, context_);
    at_ = context_.begin_;
    need(take('}'), a_field_has_no_end);
  }

  constexpr int read_number() {
    unsigned number = 0;
    for (; has_digit(); ++at_) {
      const auto digit = static_cast<unsigned>(*at_ - '0');
      need(number < 214748364 || (number == 214748364 && digit < 8),
           a_number_is_too_large);
      number = (number * 10) + digit;
    }
    return static_cast<int>(number);
  }
  /// The number of the argument that a field names, or of the next one.
  constexpr size_t read_id() {
    if (!has_digit()) {
      context_.begin_ = at_;
      return context_.next_arg_id();
    }
    const bool is_zero = take('0'); // No other digit may follow it.
    const auto id = is_zero ? size_t{0} : static_cast<size_t>(read_number());
    context_.begin_ = at_;
    context_.check_arg_id(id);
    return id;
  }
  /// Reads a width or a precision, or in braces the argument that has it. False
  /// if neither is there.
  constexpr bool read_amount(int &amount, int &from) {
    if (has_digit()) {
      amount = read_number();
      return true;
    }
    if (!take('{')) {
      return false;
    }
    from = static_cast<int>(read_id());
    context_.check_dynamic_spec_integral(static_cast<size_t>(from));
    need(take('}'), a_field_has_no_end);
    return true;
  }

  /// An align behind the first character makes that one the fill.
  constexpr void read_fill(format_spec<Char> &spec) {
    const letter_read first = detail::read_letter(at_, end_);
    if (end_ - at_ > first.units && is_align(at_[first.units])) {
      need(first.good && *at_ != '{', the_fill_is_no_character);
      // No character has more units than that, but GCC 16 doesn't know it.
      constexpr int most = sizeof(spec.fill) / sizeof(Char);
      for (int i = 0; i < first.units && i < most; ++i) {
        spec.fill[i] = *at_++;
      }
      spec.fill_size = static_cast<unsigned char>(first.units);
    }
    if (is_align(*at_)) {
      spec.align = static_cast<char>(*at_++);
    }
  }
  /// The letter at the end of a field, or 0.
  constexpr char read_type(arg_kind kind) {
    if (at_ == end_ || *at_ == '}') {
      return 0;
    }
    const unsigned unit = detail::unit_number(*at_);
    need(unit >= '?' && unit <= 'z' && knows(kind, static_cast<char>(unit)),
         this_letter_is_for_other_arguments);
    ++at_;
    need(at_ == end_ || *at_ == '}', this_letter_is_for_other_arguments);
    return static_cast<char>(unit);
  }
  /// The letter of a range or a tuple, '?' for "?s", or 0.
  constexpr char read_frame_type(frame_letters known, bool bare) {
    if (known.pair && (!bare || known.field_of_part) && take('m')) {
      return 'm';
    }
    if (!known.text || bare) {
      return 0;
    }
    const bool escaped = take('?');
    const bool is_text = take('s');
    need(is_text || !escaped, this_letter_is_for_other_arguments);
    return escaped ? '?' : is_text ? 's' : '\0';
  }
  static constexpr bool is_align(Char letter) noexcept {
    return letter == '<' || letter == '>' || letter == '^';
  }

  /// Whether a field for an argument can end with a letter.
  static constexpr bool knows(arg_kind kind, char letter) noexcept {
    constexpr uint64 for_reals = detail::letter_bits("aAeEfFgG");
    constexpr uint64 for_pointers = detail::letter_bits("pP");
    constexpr uint64 for_texts = detail::letter_bits("s?");
    uint64 good = whole_letters | detail::letter_bit('c');
    if (kind == arg_kind::boolean) {
      good = whole_letters | detail::letter_bit('s');
    } else if (kind == arg_kind::letter) {
      good |= detail::letter_bit('?');
    } else if (detail::holds_real(kind)) {
      good = for_reals;
    } else if (detail::holds_text(kind)) {
      good = for_texts;
    } else if (kind == arg_kind::pointer) {
      good = for_pointers;
    }
    return (good & detail::letter_bit(letter)) != 0;
  }
  constexpr void check(const format_spec<Char> &spec, arg_kind kind,
                       bool local) const {
    const bool is_number =
        detail::holds_real(kind) || detail::holds_whole(kind) ||
        (spec.type != 0 &&
         (whole_letters & detail::letter_bit(spec.type)) != 0);
    need(is_number || !(spec.sign != 0 || spec.alternate),
         only_numbers_take_a_sign_or_zeros);
    need(is_number || !spec.zeros || kind == arg_kind::pointer,
         only_numbers_take_a_sign_or_zeros);
    need(!local || (!detail::holds_text(kind) && kind != arg_kind::pointer),
         only_numbers_take_a_sign_or_zeros);
    need((spec.precision < 0 && spec.precision_from < 0) ||
             detail::holds_text(kind) || detail::holds_real(kind),
         only_texts_and_fractions_take_a_precision);
  }

  basic_format_parse_context<Char> &context_;
  const Char *at_;
  const Char *end_;
};

} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
