#ifndef HEADSTART_DETAIL_FORMAT_ARGS_HPP
#define HEADSTART_DETAIL_FORMAT_ARGS_HPP

#include "format_spec.hpp"
#include "insert_iterators.hpp"
#include "monostate.hpp"
#include "sequence.hpp"
#include "text_sink.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The arguments of format(): each one is in a small box of the same type, so
/// that one function writes them all.

namespace headstart {
inline namespace HEADSTART_ABI {

template <class T, class Char = char> struct formatter;
template <class Out, class Char> class basic_format_context;
template <class Context> class basic_format_arg;
template <class Context> class basic_format_args;

namespace detail {

/// An argument that only its own formatter can write. The code that reads the
/// text of format() doesn't know its type: it calls run(), which turns this
/// base back into the class that does. A constant allows that since C++11,
/// while it takes a `const void *` back only since C++26.
template <class Context> struct hidden_object {
  using parse_context = basic_format_parse_context<typename Context::char_type>;
  /// Reads the text of the field, and writes the argument.
  void (*run)(const hidden_object &me, parse_context &from, Context &to);
};
template <class Context, class T> struct known_object : hidden_object<Context> {
  constexpr explicit known_object(T &object) noexcept
      : hidden_object<Context>{&known_object::read_and_write}, value(object) {}

  static constexpr void
  read_and_write(const hidden_object<Context> &me,
                 typename hidden_object<Context>::parse_context &from,
                 Context &to) {
    using type = typename Context::template formatter_type<without_const<T>>;
    auto written_by = type();
    from.advance_to(written_by.parse(from));
    to.advance_to(static_cast<const type &>(written_by)
                      .format(static_cast<const known_object &>(me).value, to));
  }

  T &value;
};
/// The base of an object. GCC before 12 can turn it back in a constant only if
/// it comes from a pointer that could be null, as this parameter.
template <class Context, class T>
constexpr const hidden_object<Context> *
hide(const known_object<Context, T> *object) noexcept {
  return object;
}

/// Says once for each type that has no formatter that it needs one.
template <class Formatter> struct needs_formatter {
  static constexpr bool found = is_constructible_v<Formatter>;
  static_assert(found,
                "format() can't write this type: specialise "
                "headstart::formatter for it, or cast it to a type that has "
                "one, such as const void *");
};
/// Whether the formatter of a type takes it as it is, for example as const.
template <class T, class Context, class = void>
inline constexpr bool has_format = false;
template <class T, class Context>
inline constexpr bool has_format<
    T, Context,
    void_t<decltype(declval<const typename Context::template formatter_type<
                        without_const<T>> &>()
                        .format(declval<T &>(), declval<Context &>()))>> = true;

/// What is in a box. Which member it is, the kind of the argument says. That is
/// known while compiling, so it isn't in here.
template <class Context> union boxed {
  using letter = typename Context::char_type;
  /// Writes a floating-point number. Only a program that has one names such a
  /// function, so all others never compile it.
  using writer = void (*)(text_sink<letter> &to, const boxed &me,
                          const format_spec<letter> &spec);
  struct piece {
    const letter *data;
    size_t size;
  };
  struct fraction {
    double number;
    writer write;
  };
  struct long_fraction {
    const long double *number; ///< It doesn't fit in here.
    writer write;
  };

  constexpr boxed() noexcept : number(0) {}
  constexpr explicit boxed(uint64 n) noexcept : number(n) {}
  constexpr boxed(const letter *data, size_t size) noexcept
      : text{data, size} {}
  constexpr boxed(double x, writer write) noexcept : real{x, write} {}
  constexpr boxed(const long double *x, writer write) noexcept
      : long_real{x, write} {}
  constexpr explicit boxed(const void *p) noexcept : pointer(p) {}
  constexpr explicit boxed(const hidden_object<Context> *o) noexcept
      : object(o) {}
  constexpr explicit boxed(const uint64 *row) noexcept : kinds(row) {}

  uint64 number; ///< Whole numbers up to 64 bits, bool and characters.
  piece text;    ///< The size is only there if it isn't a `const char *`.
  fraction real;
  long_fraction long_real;
  const void *pointer;
  const hidden_object<Context> *object;
  const uint64 *kinds; ///< Those of more than 16 arguments.
};
template <class Context, class T>
constexpr void write_real(text_sink<typename Context::char_type> &to,
                          const boxed<Context> &me,
                          const format_spec<typename Context::char_type> &spec);

/// Puts a value into a box, if all of it fits.
template <class Context, class T>
constexpr boxed<Context> put_in_box(const T &value) noexcept {
  using box = boxed<Context>;
  using letter = typename Context::char_type;
  constexpr arg_kind kind = detail::kind_of<T, letter>();
  if constexpr (kind == arg_kind::letter) {
    // As a number it has no sign, whatever a char has here.
    using bits = typename sized_integer<sizeof(T)>::without_sign;
    return box(uint64{static_cast<bits>(value)});
  } else if constexpr (kind <= arg_kind::long_natural) {
    return box(static_cast<uint64>(value));
  } else if constexpr (kind == arg_kind::text) {
    return box(value.data(), value.size());
  } else if constexpr (kind == arg_kind::c_text) {
    return box(static_cast<const letter *>(value), 0);
  } else if constexpr (kind == arg_kind::pointer) {
    return box(static_cast<const void *>(value));
  } else {
    return box(static_cast<double>(value), &detail::write_real<Context, T>);
  }
}

/// Whether all of an argument fits into its box.
constexpr bool fits_in_box(arg_kind kind) noexcept {
  return kind != arg_kind::long_real && kind != arg_kind::object;
}

/// The kinds of so many types, 4 bits for each.
template <size_t Count> struct kind_row {
  uint64 each[(Count + 16) / 16]{};
  bool all_fit = true; ///< Into their boxes.

  /// The last kind is there only because an array can't be empty.
  constexpr explicit kind_row(const arg_kind (&all)[Count + 1]) noexcept {
    for (size_t i = 0; i < Count; ++i) {
      each[i / 16] |= static_cast<uint64>(all[i]) << (4 * (i % 16));
      all_fit = all_fit && detail::fits_in_box(all[i]);
    }
  }
  /// All of them in one number, or if there are too many, how many there are.
  [[nodiscard]] constexpr uint64 bits() const noexcept {
    return Count <= 16 ? each[0]
                       : static_cast<uint64>(arg_kind::many) | (Count << 4U);
  }
};
/// The kinds of some types. Each call of format() makes one, so there is no
/// more of a template in it than that. MSVC in C++17 reads such a list only if
/// it stands in braces.
template <class Char, class... Args>
inline constexpr kind_row<sizeof...(Args)> kinds_of{
    {detail::kind_of<Args, Char>()..., arg_kind::none},
};

/// The boxes of a call with no more than 16 arguments that all fit into them.
template <class Context, size_t Count, uint64 Kinds> struct simple_store {
  template <class... Args>
  constexpr explicit simple_store(in_place_t /*make*/, Args &...args) noexcept
      : boxes{detail::put_in_box<Context>(args)...} {}

  boxed<Context> boxes[Count];
};

/// What a box points to, if its argument doesn't fit into it. Each has a class
/// of its own, because MSVC can't turn a base back into its class if the object
/// is an element of an array.
template <size_t I, class Held> struct kept_beside {
  Held held;
};
struct nothing_beside {
  template <class T>
  constexpr explicit nothing_beside(T & /*value*/) noexcept {}
};
template <class Context, class T, arg_kind> struct keeps {
  using type = nothing_beside;
};
template <class Context, class T>
struct keeps<Context, T, arg_kind::long_real> {
  using type = long double;
};
template <class Context, class T> struct keeps<Context, T, arg_kind::object> {
  using bare = without_const<T>;
  static constexpr bool found =
      needs_formatter<typename Context::template formatter_type<bare>>::found;
  static constexpr bool takes_const = has_format<const bare, Context>;
  static_assert(!found || takes_const || has_format<T, Context>,
                "the formatter of this type has no format() const that takes "
                "it and the context");
  using type = known_object<Context, conditional_t<takes_const, const bare, T>>;
};
template <class Context, class T>
using held_as =
    typename keeps<Context, T,
                   detail::kind_of<T, typename Context::char_type>()>::type;

/// The boxes of any other call, what they point to beside them, and one more
/// box that points to the kinds. Nobody can copy it, or the boxes of the copy
/// would still point to the first one.
template <class Context, class Indices, class... Args> class mixed_store;
template <class Context, size_t... I, class... Args>
class HEADSTART_EMPTY_BASES mixed_store<Context, index_sequence<I...>, Args...>
    : kept_beside<I, held_as<Context, Args>>... {
public:
  constexpr explicit mixed_store(in_place_t /*make*/, Args &...args) noexcept
      : detail::kept_beside<I, held_as<Context, Args>>{
            held_as<Context, Args>(args),
        }...,
        boxes{
            box_of<I, Args>(args)...,
            boxed<Context>(static_cast<const uint64 *>(
                kinds_of<typename Context::char_type, Args...>.each)),
        } {}
  mixed_store(const mixed_store &) = delete;
  mixed_store &operator=(const mixed_store &) = delete;
  ~mixed_store() = default;

private:
  template <size_t N, class T>
  [[nodiscard]] constexpr boxed<Context>
  box_of([[maybe_unused]] T &value) const noexcept {
    constexpr arg_kind kind = detail::kind_of<T, typename Context::char_type>();
    if constexpr (detail::fits_in_box(kind)) {
      return detail::put_in_box<Context>(value);
    } else {
      const auto &mine =
          static_cast<const detail::kept_beside<N, held_as<Context, T>> &>(
              *this);
      if constexpr (kind == arg_kind::long_real) {
        return boxed<Context>(&mine.held,
                              &detail::write_real<Context, long double>);
      } else {
        return boxed<Context>(detail::hide(&mine.held));
      }
    }
  }

public:
  boxed<Context> boxes[sizeof...(Args) + 1];
};

/// What puts the arguments of a call into boxes. GCC 10 and 11 can't make the
/// second one in a function and return it in a constant, if it has two objects.
template <class Context, class... Args>
using store_for = conditional_t<
    kinds_of<typename Context::char_type, Args...>.all_fit &&
        sizeof...(Args) <= 16,
    simple_store<Context, sizeof...(Args) == 0 ? 1 : sizeof...(Args),
                 kinds_of<typename Context::char_type, Args...>.bits()>,
    mixed_store<Context, index_sequence_for<Args...>, Args...>>;

/// Lets the functions of format() into the classes below.
struct format_access;

} // namespace detail

/// One argument of format(), for the formatter of a user's type that looks at
/// others, such as one that says its width.
template <class Context> class basic_format_arg {
  using letter = typename Context::char_type;

public:
  /// An argument whose type only its formatter knows.
  class handle {
  public:
    constexpr void format(basic_format_parse_context<letter> &from,
                          Context &to) const {
      object_->run(*object_, from, to);
    }

  private:
    friend class basic_format_arg;
    constexpr explicit handle(
        const detail::hidden_object<Context> *object) noexcept
        : object_(object) {}
    const detail::hidden_object<Context> *object_;
  };

  constexpr basic_format_arg() noexcept = default;
  /// Whether there is an argument.
  constexpr explicit operator bool() const noexcept {
    return kind_ != detail::arg_kind::none;
  }

  /// Calls a function with the value: a bool, a character, an int, unsigned,
  /// long long or unsigned long long, a float, double or long double, a
  /// `const char *`, a string_view, a `const void *`, a handle, or monostate.
  template <class Visitor>
  constexpr decltype(auto) visit(Visitor &&visitor) const {
    return visit<decltype(static_cast<Visitor &&>(visitor)(false))>(
        static_cast<Visitor &&>(visitor));
  }
  template <class R, class Visitor> constexpr R visit(Visitor &&visitor) const {
    const auto give = [&visitor](auto value) -> R {
      return static_cast<R>(static_cast<Visitor &&>(visitor)(value));
    };
    switch (kind_) {
    case detail::arg_kind::none:
      return give(monostate());
    case detail::arg_kind::boolean:
      return give(value_.number != 0);
    case detail::arg_kind::letter:
      return give(static_cast<letter>(value_.number));
    case detail::arg_kind::whole:
      return give(static_cast<int>(value_.number));
    case detail::arg_kind::natural:
      return give(static_cast<unsigned>(value_.number));
    case detail::arg_kind::long_whole:
      return give(static_cast<long long>(value_.number));
    case detail::arg_kind::long_natural:
      return give(static_cast<unsigned long long>(value_.number));
    case detail::arg_kind::small_real:
      return give(static_cast<float>(value_.real.number));
    case detail::arg_kind::real:
      return give(value_.real.number);
    case detail::arg_kind::long_real:
      return give(*value_.long_real.number);
    case detail::arg_kind::c_text:
      return give(value_.text.data);
    case detail::arg_kind::text:
      return give(
          basic_string_view<letter>(value_.text.data, value_.text.size));
    case detail::arg_kind::pointer:
      return give(value_.pointer);
    default:
      return give(handle(value_.object));
    }
  }

private:
  friend struct detail::format_access;
  constexpr basic_format_arg(const detail::boxed<Context> &value,
                             detail::arg_kind kind) noexcept
      : value_(value), kind_(kind) {}
  detail::boxed<Context> value_;
  detail::arg_kind kind_ = detail::arg_kind::none;
};
template <class Visitor, class Context>
constexpr decltype(auto) visit_format_arg(Visitor &&visitor,
                                          basic_format_arg<Context> arg) {
  return arg.visit(static_cast<Visitor &&>(visitor));
}

/// The arguments of one call. It only points to them.
template <class Context> class basic_format_args {
public:
  template <size_t Count, detail::uint64 Kinds>
  constexpr basic_format_args(
      const detail::simple_store<Context, Count, Kinds> &store) noexcept
      : boxes_(store.boxes), kinds_(Kinds) {}
  template <class Indices, class... Args>
  constexpr basic_format_args(
      const detail::mixed_store<Context, Indices, Args...> &store) noexcept
      : boxes_(store.boxes),
        kinds_(detail::kinds_of<typename Context::char_type, Args...>.bits()) {}

  /// The argument with this number, or one that is false.
  [[nodiscard]] constexpr basic_format_arg<Context>
  get(size_t i) const noexcept;

private:
  friend struct detail::format_access;
  const detail::boxed<Context> *boxes_;
  detail::uint64 kinds_;
};
template <class Context, size_t Count, detail::uint64 Kinds>
basic_format_args(const detail::simple_store<Context, Count, Kinds> &)
    -> basic_format_args<Context>;
template <class Context, class Indices, class... Args>
basic_format_args(const detail::mixed_store<Context, Indices, Args...> &)
    -> basic_format_args<Context>;

/// What a formatter's format() gets: where it writes, and all arguments.
template <class Out, class Char> class basic_format_context {
public:
  using iterator = Out;
  using char_type = Char;
  template <class T> using formatter_type = formatter<T, Char>;

  basic_format_context(const basic_format_context &) = delete;
  basic_format_context &operator=(const basic_format_context &) = delete;

  [[nodiscard]] constexpr basic_format_arg<basic_format_context>
  arg(size_t id) const noexcept {
    return args_.get(id);
  }
  constexpr iterator out() { return static_cast<Out &&>(out_); }
  constexpr void advance_to(iterator it) { out_ = static_cast<Out &&>(it); }

private:
  friend struct detail::format_access;
  constexpr basic_format_context(Out out,
                                 basic_format_args<basic_format_context> args)
      : out_(static_cast<Out &&>(out)), args_(args) {}
  Out out_;
  basic_format_args<basic_format_context> args_;
};

namespace detail {

struct format_access {
  template <class Out, class Char>
  static constexpr const basic_format_args<basic_format_context<Out, Char>> &
  args(const basic_format_context<Out, Char> &from) noexcept {
    return from.args_;
  }
  template <class Context>
  static constexpr arg_kind kind(const basic_format_args<Context> &args,
                                 size_t i) noexcept {
    const uint64 bits = args.kinds_;
    if ((bits & 15U) == static_cast<uint64>(arg_kind::many)) {
      const auto count = static_cast<size_t>(bits >> 4U);
      return i < count ? arg_kinds{args.boxes_[count].kinds, count}[i]
                       : arg_kind::none;
    }
    return i < 16 ? static_cast<arg_kind>((bits >> (4 * i)) & 15U)
                  : arg_kind::none;
  }
  template <class Context>
  static constexpr const boxed<Context> &
  box(const basic_format_args<Context> &args, size_t i) noexcept {
    return args.boxes_[i];
  }
  template <class Context>
  static constexpr basic_format_arg<Context>
  arg(const basic_format_args<Context> &args, size_t i) noexcept {
    const arg_kind kind = format_access::kind(args, i);
    return kind == arg_kind::none
               ? basic_format_arg<Context>()
               : basic_format_arg<Context>(args.boxes_[i], kind);
  }
  template <class Out, class Char>
  static constexpr basic_format_context<Out, Char>
  context(Out out, basic_format_args<basic_format_context<Out, Char>> args) {
    return basic_format_context<Out, Char>(static_cast<Out &&>(out), args);
  }
};

/// The context that all formatters get, whatever the text goes to in the end.
template <class Char>
using sink_context =
    basic_format_context<back_insert_iterator<text_sink<Char>>, Char>;

} // namespace detail

template <class Context>
constexpr basic_format_arg<Context>
basic_format_args<Context>::get(size_t i) const noexcept {
  return detail::format_access::arg(*this, i);
}

using format_context = detail::sink_context<char>;
using wformat_context = detail::sink_context<wchar_t>;
using format_args = basic_format_args<format_context>;
using wformat_args = basic_format_args<wformat_context>;

/// Puts arguments into boxes, for vformat(). They have to stay where they are
/// as long as it needs them, so it takes no temporary ones.
template <class Context = format_context, class... Args>
[[nodiscard]] constexpr detail::store_for<Context, Args...>
make_format_args(Args &...args) noexcept {
  return detail::store_for<Context, Args...>(in_place, args...);
}
template <class... Args>
[[nodiscard]] constexpr detail::store_for<wformat_context, Args...>
make_wformat_args(Args &...args) noexcept {
  return detail::store_for<wformat_context, Args...>(in_place, args...);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
