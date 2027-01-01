#ifndef HEADSTART_PRINT_HPP
#define HEADSTART_PRINT_HPP

#include "detail/error_code.hpp"
#include "detail/format_output.hpp"
#include "format.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Texts with values in them, on the standard output or on another stream.
///
/// A stream is what the C library of the program calls a FILE *, such as stderr
/// or what fopen() gives. The program reads <cstdio> for it. Its type says
/// which fwrite() is meant, because stderr is a macro that stands for something
/// else on each system, and this header reads nothing of C.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The first argument is a stream and not a text.
template <class Stream>
using stream_only = enable_if_t<__is_class(Stream), int>;

/// Writes a text at once when all of it is known. So nothing that another
/// thread writes comes between its parts, and a formatter that throws or that
/// prints something itself disturbs nobody. An empty text makes no call.
template <class Stream>
HEADSTART_NEVER_INLINE void print_to(Stream *to, string_view text,
                                     format_args args, bool line) {
  text_keeper<char> all;
  detail::write_fields<char>(all, text, args);
  if (line) {
    all.push_back('\n');
  }
  const string_view whole = all.view();
  if (!whole.empty() &&
      fwrite(whole.data(), 1, whole.size(), to) != whole.size()) {
    const auto error = static_cast<errc>(*detail::c_error());
    detail::raise<system_error>(
        known_error{error == no_error ? errc::io_error : error});
  }
}
HEADSTART_NEVER_INLINE inline void print_text(string_view text,
                                              format_args args, bool line) {
  detail::print_to(detail::standard_output(), text, args, line);
}

} // namespace detail

/// What print() does, for arguments that are in boxes already and a text that
/// is checked only now.
inline void vprint_unicode(string_view text, format_args args) {
  detail::print_text(text, args, false);
}
inline void vprint_nonunicode(string_view text, format_args args) {
  detail::print_text(text, args, false);
}
template <class Stream, detail::stream_only<Stream> = 0>
void vprint_unicode(Stream *to, string_view text, format_args args) {
  detail::print_to(to, text, args, false);
}
template <class Stream, detail::stream_only<Stream> = 0>
void vprint_nonunicode(Stream *to, string_view text, format_args args) {
  detail::print_to(to, text, args, false);
}

/// Writes a text with values in it to the standard output, such as
/// print("{} of {}\n", done, all). If that fails, it throws a system_error.
///
/// It isn't constexpr: clang would call it for both texts in
/// `good ? print("yes") : print("no")`.
template <class... Args>
void print(format_string<Args...> text, Args &&...args) {
  detail::print_text(
      text.get(), detail::boxes_of<format_context, Args...>(in_place, args...),
      false);
}
/// The same for a stream, such as print(stderr, "{} is missing\n", name).
template <class Stream, class... Args, detail::stream_only<Stream> = 0>
void print(Stream *to, format_string<Args...> text, Args &&...args) {
  detail::print_to(to, text.get(),
                   detail::boxes_of<format_context, Args...>(in_place, args...),
                   false);
}

/// Like print(), with a new line behind the text.
template <class... Args>
void println(format_string<Args...> text, Args &&...args) {
  detail::print_text(
      text.get(), detail::boxes_of<format_context, Args...>(in_place, args...),
      true);
}
template <class Stream, class... Args, detail::stream_only<Stream> = 0>
void println(Stream *to, format_string<Args...> text, Args &&...args) {
  detail::print_to(to, text.get(),
                   detail::boxes_of<format_context, Args...>(in_place, args...),
                   true);
}
inline void println() { print("\n"); }
template <class Stream, detail::stream_only<Stream> = 0>
void println(Stream *to) {
  headstart::print(to, "\n");
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
