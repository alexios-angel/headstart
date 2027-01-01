#ifndef HEADSTART_STRING_HPP
#define HEADSTART_STRING_HPP

#include "detail/advance.hpp"
#include "detail/allocator_traits.hpp"
#include "detail/container_layers.hpp"
#include "detail/from_range.hpp"
#include "detail/number_text.hpp"
#include "detail/pmr.hpp"
#include "detail/pointer_traits.hpp"
#include "detail/remove.hpp"
#include "detail/string_store.hpp"
#include "string_view.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <string>: a text that owns its characters.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The characters of a string, and the memory that they are in. The layers
/// above add what all containers have, and what can be asked of a text.
template <class Char, class Traits, class Alloc> class string_elements {
  using traits = allocator_traits<Alloc>;
  static_assert(is_same_v<typename Traits::char_type, Char> &&
                    is_same_v<typename traits::value_type, Char>,
                "a string, its traits and its allocator have to be for the "
                "same type of characters");

public:
  using value_type = Char;
  using reference = Char &;
  using const_reference = const Char &;
  using iterator = Char *;
  using const_iterator = const Char *;
  using reverse_iterator = headstart::reverse_iterator<iterator>;
  using const_reverse_iterator = headstart::reverse_iterator<const_iterator>;
  using allocator_type = Alloc;
  using size_type = typename traits::size_type;
  using difference_type = typename traits::difference_type;
  using pointer = typename traits::pointer;
  using const_pointer = typename traits::const_pointer;

  template <class A = Alloc, if_begin<A> = 0>
  HEADSTART_CONSTEXPR20
  string_elements() noexcept(is_nothrow_constructible_v<Alloc>)
      : alloc_() {}
  HEADSTART_CONSTEXPR20 string_elements(const Alloc &alloc) noexcept
      : alloc_(alloc) {}
  /// No characters, but room for so many.
  HEADSTART_CONSTEXPR20 string_elements(const Alloc &alloc, size_t count)
      : alloc_(alloc) {
    if (count > capacity()) {
      allocate(count);
    }
  }
  /// A short text is copied with all the room that it has inside, because
  /// always the same number of bytes needs no loop.
  HEADSTART_CONSTEXPR20 string_elements(const string_elements &other,
                                        const Alloc &alloc)
      : store_(other.store_), alloc_(alloc) {
    if (store_.is_outside()) {
      copy_outside(other);
    }
  }
  HEADSTART_CONSTEXPR20 string_elements(string_elements &&other) noexcept
      : store_(other.store_), alloc_(static_cast<Alloc &&>(other.alloc_)) {
    other.store_ = {};
  }
  string_elements(const string_elements &) = delete;
  string_elements &operator=(const string_elements &) = delete;

  /// The characters as an array, with a 0 behind them.
  [[nodiscard]] HEADSTART_CONSTEXPR20 Char *data() noexcept {
    return store_.text();
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const Char *data() const noexcept {
    return store_.text();
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const Char *c_str() const noexcept {
    return store_.text();
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator begin() noexcept {
    return data();
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator begin() const noexcept {
    return data();
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator end() noexcept {
    return data() + size();
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator end() const noexcept {
    return data() + size();
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 size_t size() const noexcept {
    return store_.size();
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool empty() const noexcept {
    return size() == 0;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_t max_size() const noexcept {
    return detail::most_elements(alloc_) - 1; // One is for the 0.
  }
  /// How many characters there can be before the string needs a new block.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_t capacity() const noexcept {
    return store_.room();
  }
  /// Gets memory for this many characters at once, if there isn't enough.
  HEADSTART_CONSTEXPR20 void reserve(size_t count) {
    if (count > capacity()) {
      string_elements larger(alloc_, count);
      larger.append_text(data(), size());
      go_on_in(larger);
    }
  }
  /// Gives back the memory that no character needs.
  HEADSTART_CONSTEXPR20 void shrink_to_fit() {
    if (store_.is_outside() && rounded(size()) < capacity()) {
      string_elements smaller(alloc_, size());
      if (smaller.capacity() < capacity()) {
        smaller.append_text(data(), size());
        swap_elements(smaller);
      }
      smaller.give_back();
    }
  }
  HEADSTART_CONSTEXPR20 void clear() noexcept { set_size(0); }

  HEADSTART_CONSTEXPR20 void push_back(Char c) {
    if (!store_.add(c)) {
      append_in_new_block(__builtin_addressof(c), 1);
    }
  }
  HEADSTART_CONSTEXPR20 void pop_back() noexcept {
    HEADSTART_EXPECT(size() != 0, "pop_back() of an empty string");
    set_size(size() - 1);
  }

protected:
  // For the layers above.
  static constexpr int ends_with_0 = 1;
  HEADSTART_CONSTEXPR20 void give_back() noexcept {
    if (store_.is_outside()) {
      Char *const place = data();
      const size_t room = capacity();
      if constexpr (is_same_v<pointer, Char *>) {
        traits::deallocate(alloc_, place, room + 1);
      } else {
        traits::deallocate(alloc_, pointer_traits<pointer>::pointer_to(*place),
                           room + 1);
      }
      store_ = {};
    }
  }
  HEADSTART_CONSTEXPR20 void swap_elements(string_elements &other) noexcept {
    const auto old = store_;
    store_ = other.store_;
    other.store_ = old;
  }
  /// Takes the characters of another one, and gives its own memory back. No
  /// function of Traits may throw, so nobody has to do that in between.
  HEADSTART_CONSTEXPR20 void go_on_in(string_elements &other) noexcept {
    swap_elements(other);
    other.give_back();
  }
  HEADSTART_CONSTEXPR20 void copy_elements(const string_elements &other) {
    assign_text(other.data(), other.size());
  }
  HEADSTART_CONSTEXPR20 void move_elements(string_elements &other) {
    assign_text(other.data(), other.size());
  }

  /// Adds these characters at the end.
  HEADSTART_CONSTEXPR20 void append_text(const Char *text, size_t count) {
    const size_t old = size();
    if (count > capacity() - old) {
      append_in_new_block(text, count);
      return;
    }
    Traits::copy(set_size(old + count) + old, text, count);
  }
  /// Takes these characters in place of the old ones.
  HEADSTART_CONSTEXPR20 void assign_text(const Char *text, size_t count) {
    if (count > capacity()) {
      string_elements fresh(alloc_, count);
      fresh.append_text(text, count);
      go_on_in(fresh);
    } else {
      Traits::move(data(), text, count); // It may be a part of this string.
      set_size(count);
    }
  }
  /// The room of a block for so many characters. Memory comes in pieces of 16
  /// bytes, of which the last one is for the 0.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_t
  rounded(size_t count) const noexcept {
    const size_t most = max_size();
    return (count | 15U) < most ? count | 15U : most;
  }
  HEADSTART_TRUSTED_WRITES_BEGIN
  HEADSTART_CONSTEXPR20 Char *set_size(size_t count) noexcept {
    Char *const place = store_.text();
    store_.set_size(count);
    place[count] = Char();
    return place;
  }
  HEADSTART_TRUSTED_WRITES_END
  /// Makes this empty string one of so many characters, which aren't there yet.
  HEADSTART_CONSTEXPR20 Char *start(size_t count) {
    if (count > capacity()) {
      start_outside(count);
    }
    return set_size(count);
  }
  /// As a function that is called, it keeps the constructors short. Then a
  /// compiler sees how long a text is, and copies it without a call.
  HEADSTART_NEVER_INLINE HEADSTART_CONSTEXPR20 void
  start_outside(size_t count) {
    allocate(count);
  }
  HEADSTART_CONSTEXPR20 void allocate(size_t count) {
    if (count > max_size()) {
      detail::raise<length_error>("a string can't be so long");
    }
    const auto got = traits::allocate_at_least(alloc_, rounded(count) + 1);
    Char *const place = headstart::to_address(got.ptr);
    if constexpr (!is_same_v<Alloc, allocator<Char>>) {
      begin_all(place, got.count);
    }
    store_.go_outside(place, got.count - 1);
  }
  /// In a constant a place has to have a character before one is written there.
  static HEADSTART_CONSTEXPR20 void begin_all(Char *first, size_t count) {
    if (HEADSTART_IN_CONSTANT20) {
      for (size_t i = 0; i < count; ++i) {
        detail::make(first + i);
      }
    }
  }
  /// The size of a new block that has room for so many more characters.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_t room_for(size_t more) const {
    const size_t most = max_size();
    if (more > most - size()) {
      detail::raise<length_error>("a string can't be so long");
    }
    const size_t needed = size() + more;
    const size_t usual = capacity() < most / 2 ? 2 * capacity() : most;
    return needed > usual ? needed : usual;
  }
  /// Gets a block of its own for the text of another string, whose block it has
  /// now. As a function that is called, it keeps short copies short.
  HEADSTART_NEVER_INLINE HEADSTART_CONSTEXPR20 void
  copy_outside(const string_elements &other) {
    store_ = {};
    if (other.size() > capacity()) {
      allocate(other.size());
    }
    Traits::copy(set_size(other.size()), other.data(), other.size());
  }
  HEADSTART_COLD HEADSTART_CONSTEXPR20 void
  append_in_new_block(const Char *text, size_t count) {
    string_elements bigger(alloc_, room_for(count));
    bigger.append_text(data(), size());
    bigger.append_text(text, count);
    go_on_in(bigger);
  }
  /// Makes room for some characters in place of old ones, and gives the place.
  HEADSTART_CONSTEXPR20 Char *make_gap(size_t from, size_t old, size_t more) {
    const size_t before = size();
    const Char *const tail = data() + from + old;
    const size_t length = before - from - old;
    if (more > old && more - old > capacity() - before) {
      string_elements bigger(alloc_, room_for(more - old));
      Traits::copy(bigger.data(), data(), from);
      Traits::copy(bigger.data() + from + more, tail, length);
      go_on_in(bigger);
    } else if (more != old) {
      Traits::move(data() + from + more, tail, length);
    }
    return set_size(before - old + more) + from;
  }

  detail::string_store<Char> store_;
  HEADSTART_NO_UNIQUE_ADDRESS Alloc alloc_;
};

} // namespace detail

/// A text that grows and changes, with a 0 behind its end.
///
///     hs::string name = "Ada";
///     name += " Lovelace";
///
/// Up to 15 characters are in the string itself, so a short one needs no
/// memory. If something can't be done, the string is as before.
template <class Char, class Traits = char_traits<Char>,
          class Alloc = allocator<Char>>
class basic_string
    : public detail::readable_text<
          detail::container_functions<
              detail::string_elements<Char, Traits, Alloc>, false>,
          Traits> {
  using elements = detail::string_elements<Char, Traits, Alloc>;
  using base =
      detail::readable_text<detail::container_functions<elements, false>,
                            Traits>;
  using base::append_text;
  using base::assign_text;
  using base::give_back;
  using base::make_gap;
  using base::set_size;
  using base::start;
  using base::swap_elements;
  using alloc_traits = allocator_traits<Alloc>;
  using view = basic_string_view<Char, Traits>;
  static constexpr bool moves_quietly =
      alloc_traits::propagate_on_container_move_assignment::value ||
      alloc_traits::is_always_equal::value;

  /// Keeps a function out for all but iterators of this string, so that 0 is
  /// always the number of a character.
  template <class Place>
  using if_place =
      enable_if_t<is_same_v<Place, const Char *> || is_same_v<Place, Char *>,
                  int>;
  /// Lets in what a view can be made of. As a template, so that braces make a
  /// string and nothing else.
  template <class Text>
  using if_text = enable_if_t<is_convertible_v<const Text &, view> &&
                                  !is_convertible_v<const Text &, const Char *>,
                              int>;
  /// Whether a range is a text already, side by side in memory.
  template <class It>
  static constexpr bool is_text =
      detail::level_of<It> == detail::level::contiguous &&
      is_same_v<detail::iter_value<It>, Char>;

public:
  using traits_type = Traits;
  using base::begin;
  using base::data;
  using base::end;
  using base::npos;
  using base::push_back;
  using base::reserve;
  using base::size;
  using elements::empty;
  using elements::max_size;
  using typename base::const_iterator;
  using typename base::iterator;
  using headstart_moves_as_bytes =
      conditional_t<__is_trivially_copyable(Alloc), basic_string, void>;

  template <class A = Alloc, detail::if_begin<A> = 0>
  HEADSTART_CONSTEXPR20
  basic_string() noexcept(is_nothrow_constructible_v<Alloc>)
      : base{} {}
  explicit HEADSTART_CONSTEXPR20 basic_string(const Alloc &alloc) noexcept
      : base{{{alloc}}} {}
  /// So many characters, or all up to a 0.
  HEADSTART_CONSTEXPR20 basic_string(const Char *text, size_t count,
                                     const Alloc &alloc = Alloc())
      : base{{{alloc}}} {
    Traits::copy(start(count), text, count);
  }
  template <class A = Alloc, detail::if_allocator<A> = 0>
  HEADSTART_CONSTEXPR20 basic_string(const Char *text,
                                     const Alloc &alloc = Alloc())
      : basic_string(text, Traits::length(text), alloc) {}
  basic_string(nullptr_t) = delete;
  /// One character so many times.
  template <class A = Alloc, detail::if_allocator<A> = 0>
  HEADSTART_CONSTEXPR20 basic_string(size_t count, Char c,
                                     const Alloc &alloc = Alloc())
      : base{{{alloc}}} {
    Traits::assign(start(count), count, c);
  }
  /// Everything that a string_view can be made of.
  template <class Text, if_text<Text> = 0>
  explicit HEADSTART_CONSTEXPR20 basic_string(const Text &text,
                                              const Alloc &alloc = Alloc())
      : basic_string(view(text).data(), view(text).size(), alloc) {}
  template <class Text,
            enable_if_t<is_convertible_v<const Text &, view>, int> = 0>
  HEADSTART_CONSTEXPR20 basic_string(const Text &text, size_t from,
                                     size_t count, const Alloc &alloc = Alloc())
      : basic_string(view(text).substr(from, count), alloc) {}
  HEADSTART_CONSTEXPR20 basic_string(const basic_string &other, size_t from,
                                     const Alloc &alloc = Alloc())
      : basic_string(view(other).substr(from), alloc) {}
  /// A part of a string that nobody else uses, in its memory.
  HEADSTART_CONSTEXPR20 basic_string(basic_string &&other, size_t from,
                                     const Alloc &alloc = Alloc())
      : basic_string(static_cast<basic_string &&>(other), from, npos, alloc) {}
  HEADSTART_CONSTEXPR20 basic_string(basic_string &&other, size_t from,
                                     size_t count, const Alloc &alloc = Alloc())
      : base{{{alloc}}} {
    const view part = view(other).substr(from, count);
    if (detail::share_memory(this->alloc_, other.alloc_)) {
      other.assign(part);
      swap_elements(other);
    } else {
      append(part);
    }
  }
  template <class From, detail::if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 basic_string(From first, From last,
                                     const Alloc &alloc = Alloc())
      : basic_string(alloc) { // So its block goes back if an iterator throws.
    append_each(first, last);
  }
  template <class Range, detail::if_range_of<Range, Char> = 0>
  HEADSTART_CONSTEXPR20 basic_string(from_range_t /*tag*/, Range &&range,
                                     const Alloc &alloc = Alloc())
      : basic_string(alloc) {
    append_each(headstart::begin(range), headstart::end(range));
  }
  HEADSTART_CONSTEXPR20 basic_string(std::initializer_list<Char> list,
                                     const Alloc &alloc = Alloc())
      : basic_string(list.begin(), list.size(), alloc) {}

  HEADSTART_CONSTEXPR20 basic_string(const basic_string &other)
      : basic_string(other, alloc_traits::select_on_container_copy_construction(
                                other.alloc_)) {}
  HEADSTART_CONSTEXPR20 basic_string(const basic_string &other,
                                     const type_identity_t<Alloc> &alloc)
      : base{{{other, alloc}}} {}
  /// The other string is empty afterwards.
  HEADSTART_CONSTEXPR20 basic_string(basic_string &&other) noexcept
      : base{{{static_cast<elements &&>(other)}}} {}
  HEADSTART_CONSTEXPR20 basic_string(basic_string &&other,
                                     const type_identity_t<Alloc> &alloc)
      : base{{{alloc}}} {
    if (detail::share_memory(this->alloc_, other.alloc_)) {
      swap_elements(other);
    } else {
      append(other);
    }
  }
  HEADSTART_CONSTEXPR20 ~basic_string() { give_back(); }

  // NOLINTNEXTLINE(bugprone-unhandled-self-assignment): assign_copy() sees it.
  HEADSTART_CONSTEXPR20 basic_string &operator=(const basic_string &other) {
    this->assign_copy(other);
    return *this;
  }
  HEADSTART_CONSTEXPR20 basic_string &
  operator=(basic_string &&other) noexcept(moves_quietly) {
    this->assign_moved(other);
    return *this;
  }
  template <class Text, if_text<Text> = 0>
  HEADSTART_CONSTEXPR20 basic_string &operator=(const Text &text) {
    return assign(text);
  }
  HEADSTART_CONSTEXPR20 basic_string &operator=(const Char *text) {
    return assign(text);
  }
  basic_string &operator=(nullptr_t) = delete;
  HEADSTART_CONSTEXPR20 basic_string &operator=(Char c) {
    return assign(__builtin_addressof(c), 1);
  }
  HEADSTART_CONSTEXPR20 basic_string &
  operator=(std::initializer_list<Char> list) {
    return assign(list.begin(), list.size());
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 operator view() const noexcept {
    return view(data(), size());
  }

  /// Cuts characters off at the end, or adds copies of one.
  HEADSTART_CONSTEXPR20 void resize(size_t count, Char c = Char()) {
    if (count > size()) {
      append(count - size(), c);
    } else {
      set_size(count);
    }
  }
  /// Lets a function write up to `count` characters itself. It gets the place
  /// and this number, and gives how many the string has afterwards.
  template <class Operation>
  HEADSTART_CONSTEXPR20 void resize_and_overwrite(size_t count,
                                                  Operation operation) {
    reserve(count);
    set_size(static_cast<size_t>(
        static_cast<Operation &&>(operation)(data(), +count)));
  }

  using base::at;
  using base::back;
  using base::front;
  using base::operator[];
  [[nodiscard]] HEADSTART_CONSTEXPR20 Char &operator[](size_t i) noexcept {
    HEADSTART_EXPECT(i <= size(), "a string has no character with this number");
    return data()[i];
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 Char &at(size_t i) {
    return const_cast<Char &>(static_cast<const base *>(this)->at(i));
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 Char &front() noexcept {
    HEADSTART_EXPECT(size() != 0, "front() of an empty string");
    return data()[0];
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 Char &back() noexcept {
    HEADSTART_EXPECT(size() != 0, "back() of an empty string");
    return data()[size() - 1];
  }

  /// Adds characters at the end.
  HEADSTART_CONSTEXPR20 basic_string &append(const Char *text, size_t count) {
    append_text(text, count);
    return *this;
  }
  HEADSTART_CONSTEXPR20 basic_string &append(view text) {
    append_text(text.data(), text.size());
    return *this;
  }
  HEADSTART_CONSTEXPR20 basic_string &append(view text, size_t from,
                                             size_t count = npos) {
    return append(text.substr(from, count));
  }
  HEADSTART_CONSTEXPR20 basic_string &append(size_t count, Char c) {
    Traits::assign(make_gap(size(), 0, count), count, c);
    return *this;
  }
  template <class From, detail::if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 basic_string &append(From first, From last) {
    return replace_with(size(), 0, first, last);
  }
  HEADSTART_CONSTEXPR20 basic_string &append(std::initializer_list<Char> list) {
    return append(list.begin(), list.size());
  }
  template <class Range, detail::if_range_of<Range, Char> = 0>
  HEADSTART_CONSTEXPR20 basic_string &append_range(Range &&range) {
    return replace_with(size(), 0, headstart::begin(range),
                        headstart::end(range));
  }
  HEADSTART_CONSTEXPR20 basic_string &operator+=(view text) {
    return append(text);
  }
  HEADSTART_CONSTEXPR20 basic_string &operator+=(Char c) {
    push_back(c);
    return *this;
  }
  HEADSTART_CONSTEXPR20 basic_string &
  operator+=(std::initializer_list<Char> list) {
    return append(list);
  }

  /// Takes other characters in place of the old ones.
  HEADSTART_CONSTEXPR20 basic_string &assign(const Char *text, size_t count) {
    assign_text(text, count);
    return *this;
  }
  HEADSTART_CONSTEXPR20 basic_string &assign(const Char *text) {
    return assign(text, Traits::length(text));
  }
  template <class Text, if_text<Text> = 0>
  HEADSTART_CONSTEXPR20 basic_string &assign(const Text &text) {
    const view from = text;
    return assign(from.data(), from.size());
  }
  HEADSTART_CONSTEXPR20 basic_string &assign(view text, size_t from,
                                             size_t count = npos) {
    return assign(text.substr(from, count));
  }
  HEADSTART_CONSTEXPR20 basic_string &assign(size_t count, Char c) {
    return replace(0, size(), count, c);
  }
  HEADSTART_CONSTEXPR20 basic_string &assign(const basic_string &other) {
    return *this = other;
  }
  HEADSTART_CONSTEXPR20 basic_string &
  assign(basic_string &&other) noexcept(moves_quietly) {
    return *this = static_cast<basic_string &&>(other);
  }
  template <class From, detail::if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 basic_string &assign(From first, From last) {
    return replace_with(0, size(), first, last);
  }
  HEADSTART_CONSTEXPR20 basic_string &assign(std::initializer_list<Char> list) {
    return assign(list.begin(), list.size());
  }
  template <class Range, detail::if_range_of<Range, Char> = 0>
  HEADSTART_CONSTEXPR20 basic_string &assign_range(Range &&range) {
    return replace_with(0, size(), headstart::begin(range),
                        headstart::end(range));
  }

  /// Takes characters away: some from a number on, one at a place, or all
  /// between two places.
  HEADSTART_CONSTEXPR20 basic_string &erase(size_t from = 0,
                                            size_t count = npos) {
    make_gap(from, count_at(from, count), 0);
    return *this;
  }
  // NOLINTBEGIN(bugprone-exception-escape): what gets shorter always has room.
  template <class Place, if_place<Place> = 0>
  HEADSTART_CONSTEXPR20 iterator erase(Place where) noexcept {
    return make_gap(number_of(where), 1, 0);
  }
  template <class First, class Last, if_place<First> = 0, if_place<Last> = 0>
  HEADSTART_CONSTEXPR20 iterator erase(First first, Last last) noexcept {
    return make_gap(number_of(first), static_cast<size_t>(last - first), 0);
  }
  // NOLINTEND(bugprone-exception-escape)

  /// Adds characters in front of the one with this number.
  HEADSTART_CONSTEXPR20 basic_string &insert(size_t where, view text) {
    return replace(where, 0, text);
  }
  HEADSTART_CONSTEXPR20 basic_string &insert(size_t where, view text,
                                             size_t from, size_t count = npos) {
    return replace(where, 0, text.substr(from, count));
  }
  HEADSTART_CONSTEXPR20 basic_string &insert(size_t where, const Char *text,
                                             size_t count) {
    return replace(where, 0, view(text, count));
  }
  HEADSTART_CONSTEXPR20 basic_string &insert(size_t where, size_t count,
                                             Char c) {
    return replace(where, 0, count, c);
  }
  /// Adds characters in front of a place, and gives the place of the first.
  template <class Place, if_place<Place> = 0>
  HEADSTART_CONSTEXPR20 iterator insert(Place where, type_identity_t<Char> c) {
    return insert(where, 1, c);
  }
  template <class Place, if_place<Place> = 0>
  HEADSTART_CONSTEXPR20 iterator insert(Place where, size_t count,
                                        type_identity_t<Char> c) {
    const size_t at = number_of(where);
    replace(at, 0, count, c);
    return begin() + at;
  }
  template <class Place, class From, if_place<Place> = 0,
            detail::if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 iterator insert(Place where, From first, From last) {
    const size_t at = number_of(where);
    replace_with(at, 0, first, last);
    return begin() + at;
  }
  template <class Place, if_place<Place> = 0>
  HEADSTART_CONSTEXPR20 iterator insert(Place where,
                                        std::initializer_list<Char> list) {
    return insert(where, list.begin(), list.end());
  }
  template <class Range, detail::if_range_of<Range, Char> = 0>
  HEADSTART_CONSTEXPR20 iterator insert_range(const_iterator where,
                                              Range &&range) {
    const size_t at = number_of(where);
    replace_with(at, 0, headstart::begin(range), headstart::end(range));
    return begin() + at;
  }

  /// Takes other characters in place of some old ones.
  HEADSTART_CONSTEXPR20 basic_string &replace(size_t from, size_t old,
                                              view text) {
    old = count_at(from, old);
    if (may_have(text)) {
      const basic_string copy(text, this->alloc_);
      Traits::copy(make_gap(from, old, copy.size()), copy.data(), copy.size());
    } else {
      Traits::copy(make_gap(from, old, text.size()), text.data(), text.size());
    }
    return *this;
  }
  HEADSTART_CONSTEXPR20 basic_string &replace(size_t from, size_t old,
                                              view text, size_t text_from,
                                              size_t text_count = npos) {
    return replace(from, old, text.substr(text_from, text_count));
  }
  HEADSTART_CONSTEXPR20 basic_string &replace(size_t from, size_t old,
                                              const Char *text, size_t count) {
    return replace(from, old, view(text, count));
  }
  HEADSTART_CONSTEXPR20 basic_string &replace(size_t from, size_t old,
                                              size_t count, Char c) {
    Traits::assign(make_gap(from, count_at(from, old), count), count, c);
    return *this;
  }
  template <class First, class Last, if_place<First> = 0, if_place<Last> = 0>
  HEADSTART_CONSTEXPR20 basic_string &replace(First first, Last last,
                                              view text) {
    return replace(number_of(first), static_cast<size_t>(last - first), text);
  }
  template <class First, class Last, if_place<First> = 0, if_place<Last> = 0>
  HEADSTART_CONSTEXPR20 basic_string &replace(First first, Last last,
                                              const Char *text, size_t count) {
    return replace(first, last, view(text, count));
  }
  template <class First, class Last, if_place<First> = 0, if_place<Last> = 0>
  HEADSTART_CONSTEXPR20 basic_string &replace(First first, Last last,
                                              size_t count, Char c) {
    return replace(number_of(first), static_cast<size_t>(last - first), count,
                   c);
  }
  template <class First, class Last, class From, if_place<First> = 0,
            if_place<Last> = 0, detail::if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 basic_string &replace(First first, Last last, From from,
                                              From end) {
    return replace_with(number_of(first), static_cast<size_t>(last - first),
                        from, end);
  }
  template <class First, class Last, if_place<First> = 0, if_place<Last> = 0>
  HEADSTART_CONSTEXPR20 basic_string &
  replace(First first, Last last, std::initializer_list<Char> list) {
    return replace(first, last, view(list.begin(), list.size()));
  }
  template <class Range, detail::if_range_of<Range, Char> = 0>
  HEADSTART_CONSTEXPR20 basic_string &
  replace_with_range(const_iterator first, const_iterator last, Range &&range) {
    return replace_with(number_of(first), static_cast<size_t>(last - first),
                        headstart::begin(range), headstart::end(range));
  }

  /// A part of the string, as a string of its own.
  [[nodiscard]] HEADSTART_CONSTEXPR20 basic_string
  substr(size_t from = 0, size_t count = npos) const & {
    return basic_string(view(*this).substr(from, count));
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 basic_string
  substr(size_t from = 0, size_t count = npos) && {
    return basic_string(static_cast<basic_string &&>(*this), from, count);
  }
  /// The same without a copy: it lasts no longer than the string.
  [[nodiscard]] HEADSTART_CONSTEXPR20 view subview(size_t from = 0,
                                                   size_t count = npos) const {
    return view(*this).substr(from, count);
  }

  HEADSTART_TEXT_RELATIONS(const basic_string &, const basic_string &, view);
  HEADSTART_TEXT_RELATIONS(const basic_string &, const Char *, view);
  HEADSTART_TEXT_RELATIONS(const Char *, const basic_string &, view);
#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
  template <class C = Char, class = detail::known<std::strong_ordering, C>>
  [[nodiscard]] friend constexpr auto
  operator<=>(const basic_string &a, const basic_string &b) noexcept {
    return view(a) <=> view(b);
  }
  template <class C = Char, class = detail::known<std::strong_ordering, C>>
  [[nodiscard]] friend constexpr auto operator<=>(const basic_string &a,
                                                  const Char *b) noexcept {
    return view(a) <=> view(b);
  }
#endif

/// A string and another text, in both orders. A string that nobody else uses is
/// taken and made longer.
#define HEADSTART_STRING_PLUS(type, as_view)                                   \
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 basic_string operator+(           \
      const basic_string &a, type b) {                                         \
    return a.joined(a, as_view);                                               \
  }                                                                            \
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 basic_string operator+(           \
      basic_string &&a, type b) {                                              \
    return static_cast<basic_string &&>(a.append(as_view));                    \
  }                                                                            \
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 basic_string operator+(           \
      type b, const basic_string &a) {                                         \
    return a.joined(as_view, a);                                               \
  }                                                                            \
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 basic_string operator+(           \
      type b, basic_string &&a) {                                              \
    return static_cast<basic_string &&>(a.insert(0, as_view));                 \
  }                                                                            \
  static_assert(true)
  HEADSTART_STRING_PLUS(const Char *, view(b));
  HEADSTART_STRING_PLUS(view, b);
  HEADSTART_STRING_PLUS(Char, view(__builtin_addressof(b), 1));
#undef HEADSTART_STRING_PLUS
  [[nodiscard]] friend HEADSTART_CONSTEXPR20
      basic_string operator+(const basic_string &a, const basic_string &b) {
    return a.joined(a, b);
  }
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 basic_string
  operator+(basic_string &&a, const basic_string &b) {
    return static_cast<basic_string &&>(a.append(b));
  }
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 basic_string
  operator+(const basic_string &a, basic_string &&b) {
    return static_cast<basic_string &&>(b.insert(0, a));
  }
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 basic_string
  operator+(basic_string &&a, basic_string &&b) {
    return static_cast<basic_string &&>(a.append(b));
  }

private:
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_t
  number_of(const_iterator place) const noexcept {
    return static_cast<size_t>(place - begin());
  }
  /// How many of `count` characters there are from a number on.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_t count_at(size_t from,
                                                      size_t count) const {
    if (from > size()) {
      detail::raise<out_of_range>("a place behind the end of a string");
    }
    const size_t rest = size() - from;
    return count < rest ? count : rest;
  }
  /// Whether a text may be a part of this one, and so move while it is still
  /// needed. A constant can't compare two places, so there it always may.
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool may_have(view text) const noexcept {
    return !text.empty() &&
           (HEADSTART_IN_CONSTANT20 || (text.data() <= data() + size() &&
                                        data() < text.data() + text.size()));
  }

  /// Adds each element of a range, which may be of another type.
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void append_each(From first, End last) {
    if constexpr (detail::level_of<From> >= detail::level::forward) {
      reserve(size() + static_cast<size_t>(headstart::distance(first, last)));
    }
    for (; first != last; ++first) {
      push_back(static_cast<Char>(*first));
    }
  }
  /// Takes the elements of a range in place of some characters.
  template <class From, class End>
  HEADSTART_CONSTEXPR20 basic_string &replace_with(size_t from, size_t old,
                                                   From first, End last) {
    if constexpr (is_text<From>) {
      return first == last ? erase(from, old)
                           : replace(from, old,
                                     view(__builtin_addressof(*first),
                                          static_cast<size_t>(last - first)));
    } else {
      basic_string text(this->alloc_);
      text.append_each(first, last);
      return replace(from, old, text);
    }
  }
  /// Two texts, of which one is this string, as a new one.
  [[nodiscard]] HEADSTART_CONSTEXPR20 basic_string joined(view a,
                                                          view b) const {
    basic_string all(
        alloc_traits::select_on_container_copy_construction(this->alloc_));
    all.reserve(a.size() + b.size());
    all.append(a);
    all.append(b);
    return all;
  }
};

template <class It, class Alloc = allocator<detail::iter_value<It>>,
          detail::if_reads<It> = 0, detail::if_allocator<Alloc> = 0>
basic_string(It, It, Alloc = Alloc())
    -> basic_string<detail::iter_value<It>, char_traits<detail::iter_value<It>>,
                    Alloc>;
template <class Char, class Traits, class Alloc = allocator<Char>,
          detail::if_allocator<Alloc> = 0>
explicit basic_string(basic_string_view<Char, Traits>, const Alloc & = Alloc())
    -> basic_string<Char, Traits, Alloc>;
template <class Char, class Traits, class Alloc = allocator<Char>,
          detail::if_allocator<Alloc> = 0>
basic_string(basic_string_view<Char, Traits>, size_t, size_t,
             const Alloc & = Alloc()) -> basic_string<Char, Traits, Alloc>;
template <class Range, class Alloc = allocator<detail::range_value<Range>>,
          detail::if_allocator<Alloc> = 0>
basic_string(from_range_t, Range &&, Alloc = Alloc())
    -> basic_string<detail::range_value<Range>,
                    char_traits<detail::range_value<Range>>, Alloc>;

using string = basic_string<char>;
using wstring = basic_string<wchar_t>;
#ifdef __cpp_char8_t
using u8string = basic_string<char8_t>;
#endif
using u16string = basic_string<char16_t>;
using u32string = basic_string<char32_t>;

template <class Char, class Traits, class Alloc>
HEADSTART_CONSTEXPR20 void
swap(basic_string<Char, Traits, Alloc> &a,
     basic_string<Char, Traits, Alloc> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

/// Takes away all characters that are equal to one or pass a test, and says how
/// many there were.
template <class Char, class Traits, class Alloc, class Predicate>
HEADSTART_CONSTEXPR20 size_t erase_if(basic_string<Char, Traits, Alloc> &from,
                                      Predicate passes) {
  const size_t old = from.size();
  from.erase(headstart::remove_if(from.begin(), from.end(), passes),
             from.end());
  return old - from.size();
}
template <class Char, class Traits, class Alloc, class T = Char>
HEADSTART_CONSTEXPR20 size_t erase(basic_string<Char, Traits, Alloc> &from,
                                   const T &value) {
  return headstart::erase_if(from, [&](Char c) { return c == value; });
}

/// A number as text. Up to C++23, a floating-point one has six digits behind
/// the point, as printf() writes it for "%f". From C++26 on it has the fewest
/// digits that no other number has.
///
///     hs::to_string(42) == "42"
template <class T, detail::if_number<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 string to_string(T value) {
  return detail::number_to_text<string>(+value);
}
template <class T, detail::if_number<T> = 0>
[[nodiscard]] HEADSTART_CONSTEXPR20 wstring to_wstring(T value) {
  return detail::number_to_text<wstring>(+value);
}

/// The whole number at the beginning of a text, behind spaces and a sign.
/// `count` gets the place where it ends. With the base 0, a number has base 16
/// behind 0x, 2 behind 0b, 8 behind another 0, and otherwise 10.
///
///     hs::stoi("42 apples") == 42
///
/// Throws invalid_argument if the text doesn't begin with a number, and
/// out_of_range if that is too large for its type.
template <int Never = 0>
constexpr int stoi(string_view text, size_t *count = nullptr, int base = 10) {
  return detail::read_whole_text<detail::when_used<Never, int>>(
      text.begin(), text.end(), count, base);
}
#define HEADSTART_STRING_TO(name, type, view)                                  \
  template <int Never = 0>                                                     \
  constexpr type name(view text, size_t *count = nullptr, int base = 10) {     \
    using number = detail::when_used<Never, type>;                             \
    return detail::read_whole_text<number>(text.begin(), text.end(), count,    \
                                           base);                              \
  }                                                                            \
  static_assert(true)
HEADSTART_STRING_TO(stoi, int, wstring_view);
/// The same for longer numbers.
HEADSTART_STRING_TO(stol, long, string_view);
HEADSTART_STRING_TO(stol, long, wstring_view);
HEADSTART_STRING_TO(stoll, long long, string_view);
HEADSTART_STRING_TO(stoll, long long, wstring_view);
HEADSTART_STRING_TO(stoul, unsigned long, string_view);
HEADSTART_STRING_TO(stoul, unsigned long, wstring_view);
HEADSTART_STRING_TO(stoull, unsigned long long, string_view);
HEADSTART_STRING_TO(stoull, unsigned long long, wstring_view);
#undef HEADSTART_STRING_TO

/// The floating-point number at the beginning of a text, behind spaces and a
/// sign: "0.5", "5e-1", in base 16 "0x1p-1", or "inf" and "nan". The rest is as
/// with stoi().
template <int Never = 0>
constexpr double stod(string_view text, size_t *count = nullptr) {
  return detail::read_float_text<detail::when_used<Never, double>>(
      text.begin(), text.end(), count);
}
template <int Never = 0>
constexpr double stod(wstring_view text, size_t *count = nullptr) {
  return detail::read_float_text<detail::when_used<Never, double>>(
      text.begin(), text.end(), count);
}
template <int Never = 0>
constexpr float stof(string_view text, size_t *count = nullptr) {
  return detail::read_float_text<detail::when_used<Never, float>>(
      text.begin(), text.end(), count);
}
template <int Never = 0>
constexpr float stof(wstring_view text, size_t *count = nullptr) {
  return detail::read_float_text<detail::when_used<Never, float>>(
      text.begin(), text.end(), count);
}

template <class Char, class Alloc>
struct hash<basic_string<Char, char_traits<Char>, Alloc>>
    : detail::hash_of_text<basic_string<Char, char_traits<Char>, Alloc>> {};

inline namespace literals {
inline namespace string_literals {
HEADSTART_LITERALS_ON
#define HEADSTART_LITERAL(type, Char)                                          \
  [[nodiscard]] HEADSTART_CONSTEXPR20 type operator""s(const Char *text,       \
                                                       size_t size) {          \
    return {text, size};                                                       \
  }                                                                            \
  static_assert(true)
/// "text"s is a string. `using namespace hs::literals;` brings it.
HEADSTART_LITERAL(string, char);
#if HEADSTART_TEXT_PARAMETERS
template <detail::literal Text> [[nodiscard]] constexpr auto operator""s() {
  return basic_string<typename decltype(Text)::char_type>(Text.text, Text.size);
}
#else
HEADSTART_LITERAL(wstring, wchar_t);
#ifdef __cpp_char8_t
HEADSTART_LITERAL(u8string, char8_t);
#endif
HEADSTART_LITERAL(u16string, char16_t);
HEADSTART_LITERAL(u32string, char32_t);
#endif
#undef HEADSTART_LITERAL
HEADSTART_LITERALS_OFF
} // namespace string_literals
} // namespace literals

namespace pmr {
/// The same with memory from a memory_resource, see memory_resource.hpp.
template <class Char, class Traits = char_traits<Char>>
using basic_string =
    headstart::basic_string<Char, Traits, polymorphic_allocator<Char>>;
using string = basic_string<char>;
using wstring = basic_string<wchar_t>;
using u16string = basic_string<char16_t>;
using u32string = basic_string<char32_t>;
#ifdef __cpp_char8_t
using u8string = basic_string<char8_t>;
#endif
} // namespace pmr

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
