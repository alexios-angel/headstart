#ifndef HEADSTART_DETAIL_TEXT_SINK_HPP
#define HEADSTART_DETAIL_TEXT_SINK_HPP

#include "char_traits.hpp"
#include "contiguous.hpp"
#include "insert_iterators.hpp"
#include "pointer_traits.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Where format() and print() write their characters.

// A buffer needs no values before something is written into it. Only a constant
// of C++17 wants to have some.
#if defined(__cpp_constexpr) && __cpp_constexpr >= 201907L
#define HEADSTART_NO_VALUES
#else
#define HEADSTART_NO_VALUES                                                    \
  {                                                                            \
  }
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// A piece of memory that text is written into. When it is full, a function of
/// the class that derives from it makes room: it hands the characters on and
/// begins anew, or it gets more memory. So what writes the text needs no
/// template for each place that a text can go to. All of it works in a constant
/// of C++17.
template <class Char> class text_sink {
public:
  using value_type = Char; // back_insert_iterator asks for it.

  text_sink(const text_sink &) = delete;
  text_sink &operator=(const text_sink &) = delete;

  constexpr void push_back(Char letter) {
    if (size == room) {
      full(*this);
    }
    place[size++] = letter;
  }
  constexpr void append(const Char *text, size_t count) {
    for (; count > room - size; full(*this)) {
      const size_t now = room - size;
      char_traits<Char>::copy(place + size, text, now);
      size = room;
      text += now;
      count -= now;
    }
    char_traits<Char>::copy(place + size, text, count);
    size += count;
  }
  constexpr void append(size_t count, Char letter) {
    if (count == 0) {
      return;
    }
    for (; count > room - size; full(*this)) {
      const size_t now = room - size;
      char_traits<Char>::assign(place + size, now, letter);
      size = room;
      count -= now;
    }
    char_traits<Char>::assign(place + size, count, letter);
    size += count;
  }

  /// Whether so many characters have a place side by side now. They can be
  /// written at next_place(), and use() says how many are there.
  [[nodiscard]] constexpr bool has_room(size_t count) const noexcept {
    return room - size >= count;
  }
  [[nodiscard]] constexpr Char *next_place() const noexcept {
    return place + size;
  }
  constexpr void use(size_t count) noexcept { size += count; }

protected:
  /// Makes room for one character at least.
  using makes_room = void (*)(text_sink &me);

  constexpr text_sink(Char *first, size_t count, makes_room function) noexcept
      : place(first), room(count), full(function) {}
  ~text_sink() = default;

  Char *place;
  size_t size = 0; ///< How many characters are in it that nobody took yet.
  size_t room;
  makes_room full;
};

/// How many characters a buffer takes.
inline constexpr size_t buffer_room = 256;

/// Counts the characters, and keeps none.
template <class Char> class counting_sink : public text_sink<Char> {
public:
  constexpr counting_sink() noexcept
      : text_sink<Char>(buffer_, buffer_room, &counting_sink::count) {}
  [[nodiscard]] constexpr size_t finish() const noexcept {
    return before_ + this->size;
  }

private:
  static constexpr void count(text_sink<Char> &me) {
    auto &self = static_cast<counting_sink &>(me);
    self.before_ += self.size;
    self.size = 0;
  }

  size_t before_ = 0;
  Char buffer_[buffer_room] HEADSTART_NO_VALUES;
};

/// Whether an iterator writes to a sink.
template <class Out> inline constexpr bool ends_in_sink = false;
template <class Char>
inline constexpr bool ends_in_sink<back_insert_iterator<text_sink<Char>>> =
    true;

/// The container behind a back_insert_iterator.
template <class Container>
constexpr Container &
container_behind(back_insert_iterator<Container> it) noexcept {
  struct open : back_insert_iterator<Container> {
    constexpr explicit open(back_insert_iterator<Container> from) noexcept
        : back_insert_iterator<Container>(from) {}
    constexpr Container &get() const noexcept { return *this->container; }
  };
  return open(it).get();
}

template <class Container, class Char, class = void>
inline constexpr bool takes_appended = false;
template <class Container, class Char>
inline constexpr bool
    takes_appended<Container, Char,
                   void_t<decltype(declval<Container &>().append(
                       declval<const Char *>(), size_t{}))>> = true;
template <class Container, class Char, class = void>
inline constexpr bool takes_inserted = false;
template <class Container, class Char>
inline constexpr bool
    takes_inserted<Container, Char,
                   void_t<decltype(declval<Container &>().insert(
                       declval<Container &>().end(), declval<const Char *>(),
                       declval<const Char *>()))>> = true;

/// Writes characters through an iterator.
template <class Out, class Char>
constexpr void hand_on(Out &out, const Char *text, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    *out = text[i];
    ++out;
  }
}
/// The same for a container that takes them all at once.
template <class Container, class Char>
constexpr void hand_on(back_insert_iterator<Container> &out, const Char *text,
                       size_t count) {
  Container &to = detail::container_behind(out);
  if constexpr (takes_appended<Container, Char>) {
    to.append(text, count);
  } else if constexpr (takes_inserted<Container, Char>) {
    to.insert(to.end(), text, text + count);
  } else {
    for (size_t i = 0; i < count; ++i) {
      to.push_back(text[i]);
    }
  }
}

/// What counts the steps of an iterator. Before C++20 those that only write
/// have no such type.
template <class Out>
using step_count = conditional_t<is_same_v<iter_difference<Out>, void>,
                                 ptrdiff_t, iter_difference<Out>>;

/// How a text gets to an iterator.
enum class route : unsigned char {
  sink,   ///< It writes to a sink already.
  memory, ///< Its elements are side by side.
  buffer, ///< Characters are handed on, many at once.
};
template <class Out, class Char>
inline constexpr route route_to =
    ends_in_sink<Out>                   ? route::sink
    : is_same_v<block_value<Out>, Char> ? route::memory
                                        : route::buffer;

/// A sink whose text goes to an iterator, but no more than `most` characters.
/// finish() gives the iterator behind them, and count() says how many there
/// were in all.
template <class Char, class Out, route = route_to<Out, Char>>
class sink_to : public text_sink<Char> {
public:
  constexpr explicit sink_to(Out out, size_t most = ~size_t{0})
      : text_sink<Char>(buffer_, buffer_room, &sink_to::pass_on),
        out_(static_cast<Out &&>(out)), most_(most) {}
  [[nodiscard]] constexpr text_sink<Char> &get() noexcept { return *this; }
  constexpr Out finish() {
    pass_on(*this);
    return static_cast<Out &&>(out_);
  }
  [[nodiscard]] constexpr size_t count() const noexcept {
    return before_ + this->size;
  }

private:
  static constexpr void pass_on(text_sink<Char> &me) {
    auto &self = static_cast<sink_to &>(me);
    const size_t left =
        self.before_ < self.most_ ? self.most_ - self.before_ : 0;
    const size_t now = self.size;
    self.before_ += now;
    self.size = 0;
    detail::hand_on(self.out_, static_cast<const Char *>(self.buffer_),
                    now < left ? now : left);
  }

  Out out_;
  size_t most_;
  size_t before_ = 0;
  Char buffer_[buffer_room] HEADSTART_NO_VALUES;
};

/// The same for memory: the text is written where it belongs at once.
template <class Char, class Out>
class sink_to<Char, Out, route::memory> : public text_sink<Char> {
public:
  constexpr explicit sink_to(Out out, size_t most = ~size_t{0})
      : text_sink<Char>(headstart::to_address(out), most, &sink_to::only_count),
        out_(static_cast<Out &&>(out)), most_(most) {}
  [[nodiscard]] constexpr text_sink<Char> &get() noexcept { return *this; }
  constexpr Out finish() {
    const size_t all = count();
    out_ += static_cast<ptrdiff_t>(all < most_ ? all : most_);
    return static_cast<Out &&>(out_);
  }
  [[nodiscard]] constexpr size_t count() const noexcept {
    return before_ + this->size;
  }

private:
  static constexpr size_t rest_room = 64;
  static constexpr void only_count(text_sink<Char> &me) {
    auto &self = static_cast<sink_to &>(me);
    self.before_ += self.size;
    self.size = 0;
    self.place = self.rest_;
    self.room = rest_room;
  }

  Out out_;
  size_t most_;
  size_t before_ = 0;
  Char rest_[rest_room] HEADSTART_NO_VALUES; ///< Nobody reads it.
};

/// The same for an iterator that writes to a sink: that one is enough.
template <class Char, class Out> class sink_to<Char, Out, route::sink> {
public:
  constexpr explicit sink_to(Out out) noexcept : out_(out) {}
  [[nodiscard]] constexpr text_sink<Char> &get() const noexcept {
    return detail::container_behind(out_);
  }
  [[nodiscard]] constexpr Out finish() const noexcept { return out_; }

private:
  Out out_;
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
