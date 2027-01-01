#ifndef HEADSTART_DETAIL_FORMAT_RANGES_HPP
#define HEADSTART_DETAIL_FORMAT_RANGES_HPP

#include "../string.hpp"
#include "format_write.hpp"
#include "range_access.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// How format() writes what has parts: ranges, pairs and tuples.

namespace headstart {
inline namespace HEADSTART_ABI {

template <class First, class Second> struct pair;
template <class... T> class tuple;
template <class T> class optional;
template <class T, class Container> class stack;
template <class T, class Container> class queue;
template <class T, class Container, class Compare> class priority_queue;

namespace detail {

/// How a range is written: as [1, 2], {1, 2}, {1: 2}, or as the text that its
/// letters make. It's in this namespace because GCC would say beside string
/// that the name in here hides it.
// NOLINTNEXTLINE(performance-enum-size): the standard gives it an int.
enum class range_format { disabled, map, set, sequence, string, debug_string };

// A name without a namespace is found beside a type, too, as by a loop.
template <class R> using loop_reference = decltype(*begin(declval<R &>()));
/// Whether one can loop over it.
template <class R, class = void> inline constexpr bool is_range = false;
template <class R>
inline constexpr bool
    is_range<R, void_t<loop_reference<R>, decltype(end(declval<R &>()))>> =
        true;
template <class R> using loop_value = remove_cvref_t<loop_reference<R>>;

template <class T> inline constexpr bool is_pair_of_two = false;
template <class T, class U>
inline constexpr bool is_pair_of_two<pair<T, U>> = true;
template <class T, class U>
inline constexpr bool is_pair_of_two<tuple<T, U>> = true;

template <class R, class = void> inline constexpr bool has_keys = false;
template <class R>
inline constexpr bool has_keys<R, void_t<typename R::key_type>> = true;
template <class R, class = void> inline constexpr bool has_mapped = false;
template <class R>
inline constexpr bool has_mapped<R, void_t<typename R::mapped_type>> = true;

template <class R> constexpr range_format find_format_kind() noexcept {
  static_assert(is_range<R>, "format_kind is for ranges only");
  if constexpr (is_same_v<loop_value<R>, R>) {
    return range_format::disabled; // A path is a range of paths, for example.
  } else if constexpr (!has_keys<R>) {
    return range_format::sequence;
  } else {
    return has_mapped<R> && is_pair_of_two<loop_value<R>> ? range_format::map
                                                          : range_format::set;
  }
}

/// Whether format() takes an argument of a type.
template <class T, class Char, class = void>
inline constexpr bool is_formattable = false;
template <class T, class Char>
inline constexpr bool is_formattable<
    T, Char,
    enable_if_t<is_constructible_v<formatter<remove_cvref_t<T>, Char>>>> =
    has_format<remove_reference_t<T>, sink_context<Char>>;

} // namespace detail

#if HEADSTART_CONCEPTS
/// Whether format() takes an argument of a type.
template <class T, class Char>
concept formattable =
    is_constructible_v<formatter<remove_cvref_t<T>, Char>,
                       const formatter<remove_cvref_t<T>, Char> &> &&
    __is_assignable(formatter<remove_cvref_t<T>, Char> &,
                    const formatter<remove_cvref_t<T>, Char> &) &&
    detail::is_formattable<T, Char> &&
    requires(formatter<remove_cvref_t<T>, Char> &written_by,
             basic_format_parse_context<Char> &from) {
      requires is_same_v<decltype(written_by.parse(from)),
                         decltype(from.begin())>;
    };
#endif

using detail::range_format;

/// A program can specialise it for its own ranges.
template <class R>
inline constexpr range_format format_kind = detail::find_format_kind<R>();
template <class T>
inline constexpr range_format format_kind<optional<T>> = range_format::disabled;

namespace detail {

/// Keeps a whole text. A short one needs no memory from the heap.
template <class Char> class text_keeper : public text_sink<Char> {
  static constexpr size_t room = 500;

public:
  HEADSTART_CONSTEXPR20 text_keeper()
      : text_sink<Char>(buffer_, room, &text_keeper::pass_on) {}
  [[nodiscard]] HEADSTART_CONSTEXPR20 basic_string<Char> finish() {
    if (all_.empty()) {
      return basic_string<Char>(static_cast<const Char *>(buffer_), this->size);
    }
    pass_on(*this);
    return static_cast<basic_string<Char> &&>(all_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 basic_string_view<Char> view() {
    if (all_.empty()) {
      return {static_cast<const Char *>(buffer_), this->size};
    }
    pass_on(*this);
    return all_;
  }

private:
  static HEADSTART_CONSTEXPR20 void pass_on(text_sink<Char> &me) {
    auto &self = static_cast<text_keeper &>(me);
    self.all_.append(static_cast<const Char *>(self.buffer_), self.size);
    self.size = 0;
  }

  basic_string<Char> all_;
  Char buffer_[room];
};

/// Writes what has parts into a field that depends on the whole text.
template <class Char, class Write>
HEADSTART_CONSTEXPR20 void put_kept(text_sink<Char> &to,
                                    const format_spec<Char> &spec,
                                    const Write &write) {
  text_keeper<Char> all;
  write(static_cast<text_sink<Char> &>(all));
  const basic_string_view<Char> text = all.view();
  detail::put_text(to, text.data(), text.size(), spec);
}
/// Gives what has parts to `to`. For a width or for quotes all of it has to be
/// known first.
template <class Char, class Write>
constexpr void put_frame(text_sink<Char> &to, const format_spec<Char> &spec,
                         const Write &write) {
  if (spec.width == 0 && spec.type != '?') {
    write(to);
  } else {
    detail::put_kept(to, spec, write);
  }
}

template <class Context>
inline constexpr simple_store<Context, 1, 0> no_arguments{in_place};
/// The arguments of format() for the formatter of a part. Nobody but a test
/// makes contexts of another kind, and there a part can't ask for any.
template <class Out, class Char>
constexpr basic_format_args<sink_context<Char>>
args_for_parts(const basic_format_context<Out, Char> &from) noexcept {
  if constexpr (is_same_v<basic_format_context<Out, Char>,
                          sink_context<Char>>) {
    return format_access::args(from);
  } else {
    return no_arguments<sink_context<Char>>;
  }
}

template <class Char> struct frame_words {
  static constexpr Char comma[]{',', ' '};
  static constexpr Char colon[]{':', ' '};
  static constexpr Char square[]{'[', ']'};
  static constexpr Char curly[]{'{', '}'};
  static constexpr Char round[]{'(', ')'};
};
/// What stands around the parts and between them.
template <class Char> class frame {
  using words = frame_words<Char>;

public:
  constexpr void set_separator(basic_string_view<Char> separator) noexcept {
    separator_ = separator;
  }
  constexpr void set_brackets(basic_string_view<Char> opening,
                              basic_string_view<Char> closing) noexcept {
    opening_ = opening;
    closing_ = closing;
  }

protected:
  constexpr explicit frame(const Char *brackets) noexcept {
    use_brackets(brackets);
  }
  constexpr void use_brackets(const Char *both) noexcept {
    opening_ = {both, 1};
    closing_ = {both + 1, 1};
  }
  constexpr void use_colon() noexcept { separator_ = {words::colon, 2}; }

  /// Writes all parts with what belongs around them. `put_parts` gets a context
  /// to write to, and a function to call in front of each part.
  template <class Out, class Write>
  constexpr Out put(basic_format_context<Out, Char> &to,
                    const Write &put_parts) const {
    format_spec<Char> spec = frame_spec;
    detail::take_amounts(spec, format_access::args(to));
    sink_to<Char, Out> sink(to.out());
    detail::put_frame(sink.get(), spec, [&](text_sink<Char> &into) {
      put_all(into, detail::args_for_parts(to), put_parts);
    });
    return sink.finish();
  }

  format_spec<Char> frame_spec;

private:
  template <class Write>
  constexpr void put_all(text_sink<Char> &into,
                         basic_format_args<sink_context<Char>> args,
                         const Write &put_parts) const {
    auto inner = format_access::context(
        back_insert_iterator<text_sink<Char>>(into), args);
    into.append(opening_.data(), opening_.size());
    bool is_first = true;
    put_parts(inner, [&] {
      if (!is_first) {
        into.append(separator_.data(), separator_.size());
      }
      is_first = false;
    });
    into.append(closing_.data(), closing_.size());
  }

  basic_string_view<Char> separator_{words::comma, 2};
  basic_string_view<Char> opening_;
  basic_string_view<Char> closing_;
};

template <class Formatter, class = void>
inline constexpr bool can_escape = false;
template <class Formatter>
inline constexpr bool can_escape<
    Formatter, void_t<decltype(declval<Formatter &>().set_debug_format())>> =
    true;
/// Lets the formatter of a part read its field. Without one of its own a text
/// is written in quotes.
template <class Formatter, class Char>
constexpr void parse_part(Formatter &written_by,
                          basic_format_parse_context<Char> &from, bool quoted) {
  from.advance_to(written_by.parse(from));
  if constexpr (can_escape<Formatter>) {
    if (quoted) {
      written_by.set_debug_format();
    }
  }
}

} // namespace detail

/// Writes a range. It is for formatters of ranges that want other brackets.
template <class T, class Char = char>
class range_formatter : public detail::frame<Char> {
  using words = detail::frame_words<Char>;
  using parse_context = basic_format_parse_context<Char>;

public:
  constexpr range_formatter() : detail::frame<Char>(words::square) {}
  constexpr formatter<T, Char> &underlying() noexcept { return underlying_; }
  constexpr const formatter<T, Char> &underlying() const noexcept {
    return underlying_;
  }

  constexpr typename parse_context::iterator parse(parse_context &from) {
    detail::format_spec<Char> spec;
    const bool bare = detail::text_reader<Char>(from).read_frame(
        spec, {true, detail::is_pair_of_two<T>, is_same_v<T, Char>, true});
    if constexpr (detail::is_pair_of_two<T>) {
      if (spec.type == 'm') {
        spec.type = 0;
        write_as_map();
      }
    }
    if (bare) {
      this->set_brackets({}, {});
    }
    this->frame_spec = spec;
    const bool has_field = from.begin() != from.end() && *from.begin() == ':';
    from.advance_to(from.begin() + (has_field ? 1 : 0));
    detail::parse_part(underlying_, from, !has_field);
    return from.begin();
  }
  template <class R, class Out,
            enable_if_t<is_same_v<detail::loop_value<R>, T>, int> = 0>
  constexpr Out format(R &&range, basic_format_context<Out, Char> &to) const {
    if constexpr (is_same_v<T, Char>) {
      if (this->frame_spec.type != 0) {
        return put_letters(range, to);
      }
    }
    return this->put(to, [&](auto &inner, const auto &next) {
      for (auto &&part : range) {
        next();
        inner.advance_to(underlying_.format(part, inner));
      }
    });
  }

protected:
  constexpr void write_as_map() {
    this->use_brackets(words::curly);
    this->set_separator({words::comma, 2});
    underlying_.set_brackets({}, {});
    underlying_.set_separator({words::colon, 2});
  }

private:
  /// Writes a range of characters as the text that they make.
  template <class R, class Out>
  constexpr Out put_letters(R &range,
                            basic_format_context<Out, Char> &to) const {
    detail::format_spec<Char> spec = this->frame_spec;
    detail::take_amounts(spec, detail::format_access::args(to));
    detail::sink_to<Char, Out> sink(to.out());
    detail::put_frame(sink.get(), spec, [&](detail::text_sink<Char> &into) {
      for (auto &&letter : range) {
        into.push_back(letter);
      }
    });
    return sink.finish();
  }

  formatter<T, Char> underlying_;
};

namespace detail {

/// The formatter of a type that has none.
class no_formatter {
public:
  no_formatter() = delete;
  no_formatter(const no_formatter &) = delete;
  no_formatter &operator=(const no_formatter &) = delete;
};

template <class R, class Char> constexpr range_format kind_of_range() noexcept {
  // A text of char has no formatter for wchar_t, although it is a range.
  if constexpr (is_range<R> &&
                !detail::holds_text(detail::kind_of<R, char>())) {
    if constexpr (format_kind<R> != range_format::disabled) {
      return is_formattable<loop_reference<R>, Char> ? format_kind<R>
                                                     : range_format::disabled;
    }
  }
  return range_format::disabled;
}
template <class R, class Char> constexpr bool is_read_as_const() noexcept {
  if constexpr (is_range<const R>) {
    return is_formattable<loop_reference<const R>, Char>;
  }
  return false;
}
/// As what the formatter of a range takes it. Some views change when one looks
/// at their elements.
template <class R, class Char>
using read_range =
    conditional_t<detail::is_read_as_const<R, Char>(), const R, R>;

/// The formatter of a range.
template <class R, class Char,
          range_format Kind = detail::kind_of_range<R, Char>()>
class range_writer
    : public range_formatter<loop_value<read_range<R, Char>>, Char> {
  using base = range_formatter<loop_value<read_range<R, Char>>, Char>;

public:
  constexpr range_writer() {
    if constexpr (Kind == range_format::map) {
      static_assert(is_pair_of_two<loop_value<read_range<R, Char>>>,
                    "a range can be written like a map only if its elements "
                    "are pairs");
      this->write_as_map();
    } else if constexpr (Kind == range_format::set) {
      this->use_brackets(frame_words<Char>::curly);
    }
  }
  template <class Out>
  constexpr Out format(read_range<R, Char> &range,
                       basic_format_context<Out, Char> &to) const {
    return base::format(range, to);
  }
};
template <class R, class Char>
class range_writer<R, Char, range_format::disabled> : public no_formatter {};

/// The same for a range that is written like a string.
template <class R, class Char, bool Escaped> class letters_writer {
  static_assert(is_same_v<loop_value<R>, Char>,
                "a range can be written like a string only if its elements are "
                "characters of the same type");

public:
  constexpr typename basic_format_parse_context<Char>::iterator
  parse(basic_format_parse_context<Char> &from) {
    detail::parse_part(as_text_, from, Escaped);
    return from.begin();
  }
  template <class Out>
  HEADSTART_CONSTEXPR20 Out format(read_range<R, Char> &range,
                                   basic_format_context<Out, Char> &to) const {
    text_keeper<Char> all;
    for (auto &&letter : range) {
      all.push_back(letter);
    }
    return as_text_.format(all.view(), to);
  }

private:
  formatter<basic_string_view<Char>, Char> as_text_;
};
template <class R, class Char>
class range_writer<R, Char, range_format::string>
    : public letters_writer<R, Char, false> {};
template <class R, class Char>
class range_writer<R, Char, range_format::debug_string>
    : public letters_writer<R, Char, true> {};

/// The formatter of a stack or a queue. It writes the container in it.
template <class Adaptor, class Container, class Char,
          bool = is_formattable<Container, Char>>
class adaptor_writer : public no_formatter {};
template <class Adaptor, class Container, class Char>
class adaptor_writer<Adaptor, Container, Char, true>
    : public range_writer<Container, Char, range_format::sequence> {
  using base = range_writer<Container, Char, range_format::sequence>;
  using read = read_range<Container, Char>;
  struct reach : Adaptor {
    static constexpr auto container() noexcept { return &reach::c; }
  };

public:
  template <class Out>
  constexpr Out
  format(conditional_t<is_same_v<read, Container>, Adaptor, const Adaptor> &all,
         basic_format_context<Out, Char> &to) const {
    return base::format(all.*reach::container(), to);
  }
};

namespace named_get {
// C++17 reads get<N>(x) as a call only where it knows a template of that name.
template <size_t> void get() = delete;
template <size_t N, class Tuple>
constexpr decltype(auto) take_part(Tuple &all) noexcept {
  return get<N>(all);
}
} // namespace named_get

/// The formatter of a pair or a tuple.
template <class Char, class Tuple, class Indices, class... T>
class tuple_writer;
template <class Char, class Tuple, size_t... I, class... T>
class HEADSTART_EMPTY_BASES
    tuple_writer<Char, Tuple, index_sequence<I...>, T...>
    : public frame<Char>,
      kept_beside<I, formatter<remove_cvref_t<T>, Char>>... {
  using elements =
      conditional_t<(is_formattable<const T, Char> && ...), const Tuple, Tuple>;

public:
  constexpr tuple_writer() : frame<Char>(frame_words<Char>::round) {}
  constexpr typename basic_format_parse_context<Char>::iterator
  parse(basic_format_parse_context<Char> &from) {
    format_spec<Char> spec;
    const bool bare = text_reader<Char>(from).read_frame(
        spec, {true, sizeof...(T) == 2, false, false});
    if (spec.type == 'm') {
      this->use_colon();
    }
    if (bare || spec.type == 'm') {
      this->set_brackets({}, {});
    }
    spec.type = 0;
    this->frame_spec = spec;
    (detail::parse_part(part<I, T>(*this), from, true), ...);
    return from.begin();
  }
  template <class Out>
  constexpr Out format(elements &all,
                       basic_format_context<Out, Char> &to) const {
    return this->put(to, [&]([[maybe_unused]] auto &inner,
                             [[maybe_unused]] const auto &next) {
      ((next(), inner.advance_to(part<I, T>(*this).format(
                    named_get::take_part<I>(all), inner))),
       ...);
    });
  }

private:
  template <size_t N, class U>
  static constexpr formatter<remove_cvref_t<U>, Char> &
  part(detail::kept_beside<N, formatter<remove_cvref_t<U>, Char>>
           &all) noexcept {
    return all.held;
  }
  template <size_t N, class U>
  static constexpr const formatter<remove_cvref_t<U>, Char> &
  part(const detail::kept_beside<N, formatter<remove_cvref_t<U>, Char>>
           &all) noexcept {
    return all.held;
  }
};
template <class Char, class Tuple, class... T>
using formatter_of_parts =
    conditional_t<(is_formattable<T, Char> && ...),
                  tuple_writer<Char, Tuple, index_sequence_for<T...>, T...>,
                  no_formatter>;

} // namespace detail

template <class Char, class T, class U>
struct formatter<pair<T, U>, Char>
    : detail::formatter_of_parts<Char, pair<T, U>, T, U> {};
template <class Char, class... T>
struct formatter<tuple<T...>, Char>
    : detail::formatter_of_parts<Char, tuple<T...>, T...> {};
template <class Char, class T, class Container>
struct formatter<stack<T, Container>, Char>
    : detail::adaptor_writer<stack<T, Container>, Container, Char> {};
template <class Char, class T, class Container>
struct formatter<queue<T, Container>, Char>
    : detail::adaptor_writer<queue<T, Container>, Container, Char> {};
template <class Char, class T, class Container, class Compare>
struct formatter<priority_queue<T, Container, Compare>, Char>
    : detail::adaptor_writer<priority_queue<T, Container, Compare>, Container,
                             Char> {};

/// Whether print() may write such a value while it holds the file, and needs no
/// memory for the whole text. The formatter must not use the file itself.
template <class T>
inline constexpr bool enable_nonlocking_formatter_optimization =
    detail::kind_of<T, char>() != detail::arg_kind::object ||
    detail::kind_of<T, wchar_t>() != detail::arg_kind::object ||
    (detail::is_integer<T> && !detail::is_character<T>);
template <class T, class U>
inline constexpr bool enable_nonlocking_formatter_optimization<pair<T, U>> =
    enable_nonlocking_formatter_optimization<remove_cvref_t<T>> &&
    enable_nonlocking_formatter_optimization<remove_cvref_t<U>>;
template <class... T>
inline constexpr bool enable_nonlocking_formatter_optimization<tuple<T...>> =
    (enable_nonlocking_formatter_optimization<remove_cvref_t<T>> && ...);

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
