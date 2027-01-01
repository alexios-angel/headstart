#ifndef HEADSTART_DETAIL_TEXT_HPP
#define HEADSTART_DETAIL_TEXT_HPP

#include "char_set.hpp"
#include "char_traits.hpp"
#include "raise.hpp"
#include "stdexcept.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Everything that can be asked of a text. string and string_view share it.

namespace headstart {
inline namespace HEADSTART_ABI {

template <class Char, class Traits> class basic_string_view;

namespace detail {

template <class Traits, class Char>
constexpr int compare_texts(const Char *a, size_t a_size, const Char *b,
                            size_t b_size) noexcept {
  const size_t both = a_size < b_size ? a_size : b_size;
  const int order = Traits::compare(a, b, both);
  return order != 0 ? order : a_size == b_size ? 0 : a_size < b_size ? -1 : 1;
}

template <class View> constexpr bool are_same(View a, View b) noexcept {
  return a.size() == b.size() &&
         View::traits_type::compare(a.data(), b.data(), a.size()) == 0;
}

/// The first place where a text has a word, or -1.
template <class Traits, class Char>
constexpr size_t find_word(const Char *text, size_t size, const Char *word,
                           size_t length, size_t from) noexcept {
  if (from > size || length > size - from) {
    return static_cast<size_t>(-1);
  }
  if (length == 0) {
    return from;
  }
  const Char *at = text + from;
  const Char *const last = text + (size - length + 1);
  while (at != last) {
    at = Traits::find(at, static_cast<size_t>(last - at), *word);
    if (at == nullptr) {
      break;
    }
    if (Traits::compare(at + 1, word + 1, length - 1) == 0) {
      return static_cast<size_t>(at - text);
    }
    ++at;
  }
  return static_cast<size_t>(-1);
}
/// The last place where a text has a word, but not behind `from`.
template <class Traits, class Char>
constexpr size_t find_last_word(const Char *text, size_t size, const Char *word,
                                size_t length, size_t from) noexcept {
  if (length > size) {
    return static_cast<size_t>(-1);
  }
  size_t at = from < size - length ? from : size - length;
  while (Traits::compare(text + at, word, length) != 0) {
    if (at == 0) {
      return static_cast<size_t>(-1);
    }
    --at;
  }
  return at;
}

/// All the questions, as a layer above a class that has a text. That has
/// data(), size(), begin() and end(), and ends_with_0 is 1 if a 0 stands behind
/// it. Char is no name of a member here: Visual Studio would take that for the
/// Char of the class above.
template <class Base, class Traits, class Char = typename Base::value_type>
class readable_text : public Base {
  using view = basic_string_view<Char, Traits>;
  using set = char_set<Traits, Char>;

public:
  /// No place in the text. As a number of characters: all of them.
  static constexpr size_t npos = static_cast<size_t>(-1);

  [[nodiscard]] constexpr size_t length() const noexcept {
    return this->size();
  }

  /// The character with this number, which has to be there.
  [[nodiscard]] constexpr const Char &operator[](size_t i) const noexcept {
    HEADSTART_EXPECT(i < this->size() + Base::ends_with_0,
                     "a text has no character with this number");
    return this->data()[i];
  }
  /// The same, but throws out_of_range when it isn't there.
  [[nodiscard]] constexpr const Char &at(size_t i) const {
    if (i >= this->size()) {
      detail::raise<out_of_range>("a text has no character with this number");
    }
    return this->data()[i];
  }
  [[nodiscard]] constexpr const Char &front() const noexcept {
    HEADSTART_EXPECT(this->size() != 0, "front() of an empty text");
    return this->data()[0];
  }
  [[nodiscard]] constexpr const Char &back() const noexcept {
    HEADSTART_EXPECT(this->size() != 0, "back() of an empty text");
    return this->data()[this->size() - 1];
  }

  /// Copies characters to a place of the caller, without a 0 behind them, and
  /// says how many there were.
  constexpr size_t copy(Char *to, size_t count, size_t from = 0) const {
    const view part = all().substr(from, count);
    Traits::copy(to, part.data(), part.size());
    return part.size();
  }

  /// Negative, 0 or positive, as this text comes before, at or behind another
  /// one in a dictionary.
  [[nodiscard]] constexpr int compare(view other) const noexcept {
    return detail::compare_texts<Traits>(this->data(), this->size(),
                                         other.data(), other.size());
  }
  [[nodiscard]] constexpr int compare(size_t from, size_t count,
                                      view other) const {
    return all().substr(from, count).compare(other);
  }
  [[nodiscard]] constexpr int compare(size_t from, size_t count, view other,
                                      size_t other_from,
                                      size_t other_count = npos) const {
    return all()
        .substr(from, count)
        .compare(other.substr(other_from, other_count));
  }
  [[nodiscard]] constexpr int compare(size_t from, size_t count,
                                      const Char *other,
                                      size_t other_count) const {
    return all().substr(from, count).compare(view(other, other_count));
  }

  [[nodiscard]] constexpr bool starts_with(view begin) const noexcept {
    return this->size() >= begin.size() &&
           Traits::compare(this->data(), begin.data(), begin.size()) == 0;
  }
  [[nodiscard]] constexpr bool starts_with(Char begin) const noexcept {
    return this->size() != 0 && Traits::eq(front(), begin);
  }
  [[nodiscard]] constexpr bool starts_with(const Char *begin) const noexcept {
    return starts_with(view(begin));
  }
  [[nodiscard]] constexpr bool ends_with(view end) const noexcept {
    return this->size() >= end.size() &&
           Traits::compare(this->data() + (this->size() - end.size()),
                           end.data(), end.size()) == 0;
  }
  [[nodiscard]] constexpr bool ends_with(Char end) const noexcept {
    return this->size() != 0 && Traits::eq(back(), end);
  }
  [[nodiscard]] constexpr bool ends_with(const Char *end) const noexcept {
    return ends_with(view(end));
  }
  [[nodiscard]] constexpr bool contains(view what) const noexcept {
    return find(what) != npos;
  }
  [[nodiscard]] constexpr bool contains(Char what) const noexcept {
    return find(what) != npos;
  }
  [[nodiscard]] constexpr bool contains(const Char *what) const noexcept {
    return find(view(what)) != npos;
  }

  /// The first place of a word or a character, not before `from`.
  [[nodiscard]] constexpr size_t find(view what,
                                      size_t from = 0) const noexcept {
    return detail::find_word<Traits>(this->data(), this->size(), what.data(),
                                     what.size(), from);
  }
  [[nodiscard]] constexpr size_t find(const Char *what, size_t from,
                                      size_t count) const noexcept {
    return find(view(what, count), from);
  }
  [[nodiscard]] constexpr size_t find(const Char *what,
                                      size_t from = 0) const noexcept {
    return find(view(what), from);
  }
  [[nodiscard]] constexpr size_t find(Char what,
                                      size_t from = 0) const noexcept {
    if (from >= this->size()) {
      return npos;
    }
    const Char *const begin = this->data();
    const Char *const found =
        Traits::find(begin + from, this->size() - from, what);
    return found == nullptr ? npos : static_cast<size_t>(found - begin);
  }

  /// The last place of a word or a character, not behind `from`.
  [[nodiscard]] constexpr size_t rfind(view what,
                                       size_t from = npos) const noexcept {
    return detail::find_last_word<Traits>(this->data(), this->size(),
                                          what.data(), what.size(), from);
  }
  [[nodiscard]] constexpr size_t rfind(const Char *what, size_t from,
                                       size_t count) const noexcept {
    return rfind(view(what, count), from);
  }
  [[nodiscard]] constexpr size_t rfind(const Char *what,
                                       size_t from = npos) const noexcept {
    return rfind(view(what), from);
  }
  [[nodiscard]] constexpr size_t rfind(Char what,
                                       size_t from = npos) const noexcept {
    return rfind(view(__builtin_addressof(what), 1), from);
  }

// NOLINTBEGIN(bugprone-macro-parentheses): they are names, types and signs.
/// Four functions that search for any of a few characters, or for any other.
#define HEADSTART_FIND_IN_SET(name, search, wanted, start)                     \
  [[nodiscard]] constexpr size_t name(view what, size_t from = start)          \
      const noexcept {                                                         \
    return detail::search<wanted>(this->data(), this->size(), from,            \
                                  set(what.data(), what.size()));              \
  }                                                                            \
  [[nodiscard]] constexpr size_t name(const Char *what, size_t from,           \
                                      size_t count) const noexcept {           \
    return name(view(what, count), from);                                      \
  }                                                                            \
  [[nodiscard]] constexpr size_t name(const Char *what, size_t from = start)   \
      const noexcept {                                                         \
    return name(view(what), from);                                             \
  }                                                                            \
  [[nodiscard]] constexpr size_t name(Char what, size_t from = start)          \
      const noexcept {                                                         \
    return name(view(__builtin_addressof(what), 1), from);                     \
  }                                                                            \
  static_assert(true)
  HEADSTART_FIND_IN_SET(find_first_of, find_in_set, true, 0);
  HEADSTART_FIND_IN_SET(find_last_of, find_last_in_set, true, npos);
  HEADSTART_FIND_IN_SET(find_first_not_of, find_in_set, false, 0);
  HEADSTART_FIND_IN_SET(find_last_not_of, find_last_in_set, false, npos);
#undef HEADSTART_FIND_IN_SET
  // NOLINTEND(bugprone-macro-parentheses)

private:
  [[nodiscard]] constexpr view all() const noexcept {
    return view(this->data(), this->size());
  }
};

// NOLINTBEGIN(bugprone-macro-parentheses): they are types and signs.
/// All comparisons of two texts, inside of a class that is one of them. The
/// parameters are its type, and one that a view can be made of.
#define HEADSTART_TEXT_RELATION(left, right, view, sign)                       \
  [[nodiscard]] friend constexpr bool operator sign(left a,                    \
                                                    right b) noexcept {        \
    return view(a).compare(view(b)) sign 0;                                    \
  }
#define HEADSTART_TEXT_RELATIONS(left, right, view)                            \
  [[nodiscard]] friend constexpr bool operator==(left a, right b) noexcept {   \
    return detail::are_same(view(a), view(b));                                 \
  }                                                                            \
  [[nodiscard]] friend constexpr bool operator!=(left a, right b) noexcept {   \
    return !detail::are_same(view(a), view(b));                                \
  }                                                                            \
  HEADSTART_TEXT_RELATION(left, right, view, <)                                \
  HEADSTART_TEXT_RELATION(left, right, view, >)                                \
  HEADSTART_TEXT_RELATION(left, right, view, <=)                               \
  HEADSTART_TEXT_RELATION(left, right, view, >=)                               \
  static_assert(true)
// NOLINTEND(bugprone-macro-parentheses)

/// What the traits say about the order of two texts.
template <class Traits, class = void> struct text_order {
  using type = typename later<std::weak_ordering, Traits>::type;
};
template <class Traits>
struct text_order<Traits, void_t<typename Traits::comparison_category>> {
  using type = typename Traits::comparison_category;
};

} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
