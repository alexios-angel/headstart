#ifndef HEADSTART_DETAIL_STREAM_TEXT_HPP
#define HEADSTART_DETAIL_STREAM_TEXT_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// << and >> for the engines and distributions of <random>. They work with
/// every stream that has the functions of a std::basic_ios.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

template <class Stream, class = void> inline constexpr bool is_stream = false;
template <class Stream>
inline constexpr bool
    is_stream<Stream, void_t<decltype(declval<Stream &>().fill(
                          declval<Stream &>().widen(' ')))>> = true;

/// Has a stream write and read plain numbers, with enough digits for every
/// type. At the end it is as before.
template <class Stream> class plain_numbers {
public:
  HEADSTART_CONSTEXPR20 explicit plain_numbers(Stream &stream)
      : stream_(stream),
        flags_(stream.flags(Stream::dec | Stream::left | Stream::skipws |
                            Stream::scientific)),
        fill_(stream.fill(stream.widen(' '))),
        precision_(stream.precision(36)) {}
  plain_numbers(const plain_numbers &) = delete;
  plain_numbers &operator=(const plain_numbers &) = delete;
  HEADSTART_CONSTEXPR20 ~plain_numbers() {
    stream_.flags(flags_);
    stream_.fill(fill_);
    stream_.precision(precision_);
  }

private:
  Stream &stream_;
  decltype(declval<Stream &>().flags()) flags_;
  decltype(declval<Stream &>().fill()) fill_;
  decltype(declval<Stream &>().precision()) precision_;
};

/// A base for what has a text. The class shows each part of its state to a
/// function that it gets with show_state(), and that says whether it could read
/// the part. `Base` is the class that is made from this one, if that is only
/// another base of `Derived`.
template <class Derived, class Base = Derived> class has_text {
  friend Derived;
  friend Base;
  has_text() = default;

  /// Whether the state can be one after its parts were read. A class for which
  /// that isn't sure has such a function of its own.
  [[nodiscard]] static constexpr bool is_state() { return true; }

  template <class Stream>
  static HEADSTART_CONSTEXPR20 void write(Stream &to, Derived copy) {
    const plain_numbers<Stream> format(to);
    bool is_first = true;
    copy.show_state([&to, &is_first](const auto &part) {
      if (!is_first) {
        to << ' ';
      }
      is_first = false;
      to << part;
      return true;
    });
  }
  /// If the text isn't a state, the object stays as it is.
  template <class Stream>
  static HEADSTART_CONSTEXPR20 void read(Stream &from, Derived &object) {
    const plain_numbers<Stream> format(from);
    Derived copy(object);
    copy.show_state([&from](auto &part) {
      from >> part;
      return !from.fail();
    });
    if (!from.fail() && !copy.is_state()) {
      from.setstate(Stream::failbit);
    }
    if (!from.fail()) {
      object = copy;
    }
  }

  template <class Stream, enable_if_t<is_stream<Stream>, int> = 0>
  friend HEADSTART_CONSTEXPR20 Stream &operator<<(Stream &to,
                                                  const Derived &object) {
    has_text::write(to, object);
    return to;
  }
  template <class Stream, enable_if_t<is_stream<Stream>, int> = 0>
  friend HEADSTART_CONSTEXPR20 Stream &operator>>(Stream &from,
                                                  Derived &object) {
    has_text::read(from, object);
    return from;
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
