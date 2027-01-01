#ifndef HEADSTART_FORMAT_HPP
#define HEADSTART_FORMAT_HPP

#include "detail/format_ranges.hpp"
#include "detail/format_real.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Texts with values in them. Whether both fit is checked while compiling.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
class thread_id;

/// The formatter of the types that format() knows.
template <class T, class Char, arg_kind Kind = kind_of<T, Char>()>
class usual_formatter {
  using parse_context = basic_format_parse_context<Char>;

public:
  constexpr typename parse_context::iterator parse(parse_context &from) {
    format_spec<Char> spec;
    text_reader<Char>(from).read_spec(Kind, spec);
    spec_ = spec;
    return from.begin();
  }
  /// Writes as "{:?}" does from now on. Only characters and texts have it.
  template <bool Yes = Kind == arg_kind::letter || detail::holds_text(Kind),
            enable_if_t<Yes, int> = 0>
  constexpr void set_debug_format() noexcept {
    spec_.type = '?';
  }
  template <class Out>
  constexpr Out format(const T &value,
                       basic_format_context<Out, Char> &to) const {
    using context = basic_format_context<Out, Char>;
    format_spec<Char> spec = spec_;
    detail::take_amounts(spec, format_access::args(to));
    sink_to<Char, Out> sink(to.out());
    if constexpr (detail::holds_whole(Kind) && sizeof(T) > 8) {
      using number = typename sized_integer<sizeof(T)>::without_sign;
      const bool negative = has_sign<T> && value < 0;
      const auto size = static_cast<number>(value);
      detail::put_whole(sink.get(), negative ? 0 - size : size, negative, spec);
    } else if constexpr (Kind == arg_kind::long_real) {
      detail::write_real<context, T>(
          sink.get(),
          boxed<context>(&value, &detail::write_real<context, long double>),
          spec);
    } else {
      detail::put_value(sink.get(), Kind, detail::put_in_box<context>(value),
                        spec);
    }
    return sink.finish();
  }

private:
  format_spec<Char> spec_;
};
/// Of all other types only ranges have one, unless somebody writes it.
template <class T, class Char>
class usual_formatter<T, Char, arg_kind::object>
    : public range_writer<T, Char> {};

/// The formatter of a thread's number. It has only a width.
template <class Id, class Char, bool = kind_of<int, Char>() == arg_kind::whole>
class id_writer : public no_formatter {};
template <class Id, class Char> class id_writer<Id, Char, true> {
public:
  constexpr typename basic_format_parse_context<Char>::iterator
  parse(basic_format_parse_context<Char> &from) {
    format_spec<Char> spec;
    text_reader<Char>(from).read_frame(spec, {});
    spec_ = spec;
    return from.begin();
  }
  template <class Out>
  constexpr Out format(const Id &id,
                       basic_format_context<Out, Char> &to) const {
    format_spec<Char> spec = spec_;
    detail::take_amounts(spec, format_access::args(to));
    sink_to<Char, Out> sink(to.out());
    detail::put_whole(sink.get(), uint64{id.number()}, false, spec);
    return sink.finish();
  }

private:
  format_spec<Char> spec_;
};

} // namespace detail

/// Reads what a field says about a value of type T, and writes the value. A
/// program can specialise it for its own types.
template <class T, class Char>
struct formatter : detail::usual_formatter<T, Char> {};
#ifdef __SIZEOF_INT128__
template <class Char>
struct formatter<detail::int128, Char>
    : detail::usual_formatter<detail::int128, Char,
                              detail::kind_of<long long, Char>()> {};
template <class Char>
struct formatter<detail::uint128, Char>
    : detail::usual_formatter<detail::uint128, Char,
                              detail::kind_of<unsigned long long, Char>()> {};
#endif
template <class Char>
struct formatter<detail::thread_id, Char>
    : detail::id_writer<detail::thread_id, Char> {};
template <>
inline constexpr bool
    enable_nonlocking_formatter_optimization<detail::thread_id> = true;

namespace detail {

/// Finds the mistakes in the text of format() while compiling.
template <class Char> struct field_checker {
  using parse_context = basic_format_parse_context<Char>;

  arg_kinds kinds;
  void (*const *parsers)(parse_context &from); ///< Those of users' types.

  constexpr void add_text(const Char * /*first*/,
                          const Char * /*last*/) const noexcept {}
  constexpr void add_field(size_t id, parse_context &from) const {
    if (kinds[id] == arg_kind::object) {
      parsers[id](from);
    } else {
      format_spec<Char> spec;
      text_reader<Char>(from).read_spec(kinds[id], spec);
    }
  }
};
template <class T, class Char>
constexpr void parse_field(basic_format_parse_context<Char> &from) {
  using type = formatter<without_const<T>, Char>;
  if constexpr (needs_formatter<type>::found) {
    auto parsed = type();
    from.advance_to(parsed.parse(from));
  }
}
template <class T, class Char> constexpr auto find_parser() noexcept {
  using parser = void (*)(basic_format_parse_context<Char> &from);
  if constexpr (detail::kind_of<T, Char>() == arg_kind::object) {
    return parser{&detail::parse_field<T, Char>};
  } else {
    return parser{nullptr};
  }
}
template <class Char>
constexpr void read_checked(basic_string_view<Char> text,
                            field_checker<Char> fields) {
  basic_format_parse_context<Char> from(text, fields.kinds.count);
  text_reader<Char>::tell(from, fields.kinds);
  text_reader<Char>(from).read_all(fields);
}
/// Gives the text back. While compiling it reads the text before that.
template <class Char, class... Args>
constexpr basic_string_view<Char> check_text(basic_string_view<Char> text) {
  if (__builtin_is_constant_evaluated()) {
    constexpr const auto &row = kinds_of<Char, Args...>;
    const arg_kinds known{row.each, sizeof...(Args)};
    if constexpr (row.all_fit) {
      detail::read_checked<Char>(text, {known, nullptr});
    } else {
      constexpr void (*parsers[])(basic_format_parse_context<Char> &){
          detail::find_parser<Args, Char>()...};
      detail::read_checked<Char>(text, {known, parsers});
    }
  }
  return text;
}

/// A text for format() that is known only when the program runs. It points to
/// what somebody else has, so nobody can copy it to use it later.
template <class Char> class dynamic_text {
public:
  constexpr dynamic_text(basic_string_view<Char> text) noexcept : text_(text) {}
  dynamic_text(const dynamic_text &) = delete;
  dynamic_text &operator=(const dynamic_text &) = delete;
  ~dynamic_text() = default;
  [[nodiscard]] constexpr basic_string_view<Char> get() const noexcept {
    return text_;
  }

private:
  basic_string_view<Char> text_;
};

/// Whether a text comes from an object that isn't an array.
template <class T, class Char>
inline constexpr bool is_text_object =
    is_convertible_v<const T &, basic_string_view<Char>>;
template <class T, size_t N, class Char>
inline constexpr bool is_text_object<T[N], Char> = false;

} // namespace detail

/// A text that format() takes for arguments of these types. From C++20 on a
/// wrong one is an error while compiling.
template <class Char, class... Args> class basic_format_string {
public:
  HEADSTART_CONSTEVAL basic_format_string(const Char *text)
      : text_(detail::check_text<Char, remove_reference_t<Args>...>(text)) {}
  template <class Text,
            enable_if_t<detail::is_text_object<Text, Char>, int> = 0>
  HEADSTART_CONSTEVAL basic_format_string(const Text &text)
      : text_(detail::check_text<Char, remove_reference_t<Args>...>(text)) {}
  constexpr basic_format_string(detail::dynamic_text<Char> text) noexcept
      : text_(text.get()) {}

  [[nodiscard]] constexpr basic_string_view<Char> get() const noexcept {
    return text_;
  }

private:
  basic_string_view<Char> text_;
};
template <class... Args>
using format_string = basic_format_string<char, type_identity_t<Args>...>;
template <class... Args>
using wformat_string = basic_format_string<wchar_t, type_identity_t<Args>...>;

/// Lets format() take a text that isn't known while compiling. If it is wrong,
/// format() throws.
[[nodiscard]] constexpr detail::dynamic_text<char>
dynamic_format(string_view text) noexcept {
  return {text};
}
[[nodiscard]] constexpr detail::dynamic_text<wchar_t>
dynamic_format(wstring_view text) noexcept {
  return {text};
}

namespace detail {
/// The boxes for the arguments of a function that takes them as Args &&.
template <class Context, class... Args>
using boxes_of = store_for<Context, remove_reference_t<Args>...>;
} // namespace detail

/// Where format_to_n() stopped, and how long the whole text is.
template <class Out> struct format_to_n_result {
  Out out;
  detail::step_count<Out> size;
};

namespace detail {

// These stay out of line, so that one more call of format() adds no more than
// its arguments to a program.
template <class Char>
HEADSTART_NEVER_INLINE HEADSTART_CONSTEXPR20 basic_string<Char>
write_string(basic_string_view<Char> text,
             basic_format_args<sink_context<Char>> args) {
  text_keeper<Char> all;
  detail::write_fields<Char>(all, text, args);
  return all.finish();
}
template <class Char, class Out>
HEADSTART_NEVER_INLINE constexpr Out
write_to(Out out, basic_string_view<Char> text,
         basic_format_args<sink_context<Char>> args) {
  sink_to<Char, Out> sink(static_cast<Out &&>(out));
  detail::write_fields(sink.get(), text, args);
  return sink.finish();
}
template <class Char, class Out>
HEADSTART_NEVER_INLINE constexpr format_to_n_result<Out>
write_to_n(Out out, step_count<Out> most, basic_string_view<Char> text,
           basic_format_args<sink_context<Char>> args) {
  constexpr route usual = route_to<Out, Char>;
  sink_to<Char, Out, usual == route::sink ? route::buffer : usual> sink(
      static_cast<Out &&>(out), most > 0 ? static_cast<size_t>(most) : 0);
  detail::write_fields(sink.get(), text, args);
  const auto size = static_cast<step_count<Out>>(sink.count());
  return {sink.finish(), size};
}
template <class Char>
HEADSTART_NEVER_INLINE constexpr size_t
count_text(basic_string_view<Char> text,
           basic_format_args<sink_context<Char>> args) {
  counting_sink<Char> sink;
  detail::write_fields<Char>(sink, text, args);
  return sink.finish();
}

} // namespace detail

/// What format() does, for arguments that are in boxes already and a text that
/// is checked only now.
[[nodiscard]] HEADSTART_CONSTEXPR20 string vformat(string_view text,
                                                   format_args args) {
  return detail::write_string(text, args);
}
[[nodiscard]] HEADSTART_CONSTEXPR20 wstring vformat(wstring_view text,
                                                    wformat_args args) {
  return detail::write_string(text, args);
}
template <class Out>
constexpr Out vformat_to(Out out, string_view text, format_args args) {
  return detail::write_to(static_cast<Out &&>(out), text, args);
}
template <class Out>
constexpr Out vformat_to(Out out, wstring_view text, wformat_args args) {
  return detail::write_to(static_cast<Out &&>(out), text, args);
}

/// Puts values into the fields of a text, such as format("{} is {:.1f}%", name,
/// share).
template <class... Args>
[[nodiscard]] HEADSTART_CONSTEXPR20 string format(format_string<Args...> text,
                                                  Args &&...args) {
  return detail::write_string<char>(
      text.get(), detail::boxes_of<format_context, Args...>(in_place, args...));
}
template <class... Args>
[[nodiscard]] HEADSTART_CONSTEXPR20 wstring format(wformat_string<Args...> text,
                                                   Args &&...args) {
  return detail::write_string<wchar_t>(
      text.get(),
      detail::boxes_of<wformat_context, Args...>(in_place, args...));
}

/// Writes the text through an iterator, and returns it.
template <class Out, class... Args>
constexpr Out format_to(Out out, format_string<Args...> text, Args &&...args) {
  return detail::write_to<char>(
      static_cast<Out &&>(out), text.get(),
      detail::boxes_of<format_context, Args...>(in_place, args...));
}
template <class Out, class... Args>
constexpr Out format_to(Out out, wformat_string<Args...> text, Args &&...args) {
  return detail::write_to<wchar_t>(
      static_cast<Out &&>(out), text.get(),
      detail::boxes_of<wformat_context, Args...>(in_place, args...));
}

/// The same, but it stops behind `most` characters.
template <class Out, class... Args>
constexpr format_to_n_result<Out>
format_to_n(Out out, detail::step_count<Out> most, format_string<Args...> text,
            Args &&...args) {
  return detail::write_to_n<char>(
      static_cast<Out &&>(out), most, text.get(),
      detail::boxes_of<format_context, Args...>(in_place, args...));
}
template <class Out, class... Args>
constexpr format_to_n_result<Out>
format_to_n(Out out, detail::step_count<Out> most, wformat_string<Args...> text,
            Args &&...args) {
  return detail::write_to_n<wchar_t>(
      static_cast<Out &&>(out), most, text.get(),
      detail::boxes_of<wformat_context, Args...>(in_place, args...));
}

/// How many characters format() would write.
template <class... Args>
[[nodiscard]] constexpr size_t formatted_size(format_string<Args...> text,
                                              Args &&...args) {
  return detail::count_text<char>(
      text.get(), detail::boxes_of<format_context, Args...>(in_place, args...));
}
template <class... Args>
[[nodiscard]] constexpr size_t formatted_size(wformat_string<Args...> text,
                                              Args &&...args) {
  return detail::count_text<wchar_t>(
      text.get(),
      detail::boxes_of<wformat_context, Args...>(in_place, args...));
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
