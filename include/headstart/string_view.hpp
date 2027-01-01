#ifndef HEADSTART_STRING_VIEW_HPP
#define HEADSTART_STRING_VIEW_HPP

#include "detail/hash.hpp"
#include "detail/iterator_traits.hpp"
#include "detail/literal.hpp"
#include "detail/range_access.hpp"
#include "detail/reverse_iterator.hpp"
#include "detail/text.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <string_view>: a text that belongs to somebody else.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// What a string_view consists of. text.hpp adds what can be asked of a text.
template <class Char> class view_elements {
public:
  using value_type = Char;

  constexpr view_elements() noexcept = default;
  constexpr view_elements(const Char *text, size_t size) noexcept
      : text_(text), size_(size) {}

  [[nodiscard]] constexpr const Char *data() const noexcept { return text_; }
  [[nodiscard]] constexpr size_t size() const noexcept { return size_; }
  [[nodiscard]] constexpr const Char *begin() const noexcept { return text_; }
  [[nodiscard]] constexpr const Char *end() const noexcept {
    return text_ + size_;
  }

protected:
  static constexpr int ends_with_0 = 0;
  const Char *text_ = nullptr;
  size_t size_ = 0;
};

} // namespace detail

/// Where a text begins, and how long it is.
///
///     constexpr hs::string_view name = "Ada Lovelace";
///     static_assert(name.substr(4).starts_with("Love"));
///
/// It is copied as fast as two numbers. The text itself has to stay as long as
/// somebody looks at it, and it needn't have a 0 at its end.
template <class Char, class Traits = char_traits<Char>>
class basic_string_view
    : public detail::readable_text<detail::view_elements<Char>, Traits> {
  using base = detail::readable_text<detail::view_elements<Char>, Traits>;
  /// Something else that has a text of these characters in one block.
  template <class Range,
            class Data = decltype(headstart::data(declval<Range &>()))>
  using if_text =
      enable_if_t<is_same_v<remove_cvref_t<decltype(*Data())>, Char> &&
                      !is_convertible_v<Range, basic_string_view> &&
                      !is_convertible_v<Range, const Char *>,
                  int>;

public:
  using traits_type = Traits;
  using pointer = Char *;
  using const_pointer = const Char *;
  using reference = Char &;
  using const_reference = const Char &;
  using const_iterator = const Char *;
  using iterator = const_iterator;
  using const_reverse_iterator = headstart::reverse_iterator<const Char *>;
  using reverse_iterator = const_reverse_iterator;
  using size_type = size_t;
  using difference_type = ptrdiff_t;

  using base::npos;

  constexpr basic_string_view() noexcept = default;
  constexpr basic_string_view(const Char *text, size_t size) noexcept
      : base{{text, size}} {}
  /// All characters up to a 0.
  constexpr basic_string_view(const Char *text) noexcept
      : base{{text, Traits::length(text)}} {}
  basic_string_view(nullptr_t) = delete;
  /// The characters from the first to the last, side by side in memory.
  template <class It, class End,
            enable_if_t<detail::level_of<It> == detail::level::contiguous &&
                            is_same_v<detail::iter_value<It>, Char> &&
                            !is_convertible_v<End, size_t>,
                        int> = 0>
  constexpr basic_string_view(It first, End last)
      : basic_string_view(first == last ? nullptr : __builtin_addressof(*first),
                          static_cast<size_t>(last - first)) {}
  template <class Range, if_text<Range> = 0>
  explicit constexpr basic_string_view(Range &&range)
      : basic_string_view(headstart::data(range),
                          static_cast<size_t>(headstart::size(range))) {}

  [[nodiscard]] constexpr bool empty() const noexcept {
    return this->size_ == 0;
  }
  [[nodiscard]] constexpr size_t max_size() const noexcept {
    return npos / 2 / sizeof(Char);
  }

  [[nodiscard]] constexpr const_iterator cbegin() const noexcept {
    return this->text_;
  }
  [[nodiscard]] constexpr const_iterator cend() const noexcept {
    return this->text_ + this->size_;
  }
  /// The last character and the place before the first one, for a walk from
  /// the back to the front.
  [[nodiscard]] constexpr const_reverse_iterator rbegin() const noexcept {
    return const_reverse_iterator(cend());
  }
  [[nodiscard]] constexpr const_reverse_iterator rend() const noexcept {
    return const_reverse_iterator(cbegin());
  }
  [[nodiscard]] constexpr const_reverse_iterator crbegin() const noexcept {
    return rbegin();
  }
  [[nodiscard]] constexpr const_reverse_iterator crend() const noexcept {
    return rend();
  }

  /// Leaves out some characters at the beginning, or at the end.
  constexpr void remove_prefix(size_t count) noexcept {
    HEADSTART_EXPECT(count <= this->size_,
                     "remove_prefix() of more than there is");
    this->text_ += count;
    this->size_ -= count;
  }
  constexpr void remove_suffix(size_t count) noexcept {
    HEADSTART_EXPECT(count <= this->size_,
                     "remove_suffix() of more than there is");
    this->size_ -= count;
  }
  /// A part of the text. It ends where the text does if that is earlier.
  [[nodiscard]] constexpr basic_string_view substr(size_t from = 0,
                                                   size_t count = npos) const {
    if (from > this->size_) {
      detail::raise<out_of_range>("substr() behind the end of a text");
    }
    const size_t rest = this->size_ - from;
    return {this->text_ + from, count < rest ? count : rest};
  }
  constexpr void swap(basic_string_view &other) noexcept {
    const basic_string_view old = *this;
    *this = other;
    other = old;
  }

  HEADSTART_TEXT_RELATIONS(basic_string_view, basic_string_view,
                           basic_string_view);
#if HEADSTART_CONCEPTS && HEADSTART_SPACESHIP
  template <class C = Char, class = detail::known<std::strong_ordering, C>>
  [[nodiscard]] friend constexpr auto
  operator<=>(basic_string_view a, basic_string_view b) noexcept {
    using order = typename detail::text_order<Traits>::type;
    return static_cast<order>(a.compare(b) <=> 0);
  }
#endif
};

template <
    class It, class End,
    enable_if_t<detail::level_of<It> == detail::level::contiguous, int> = 0>
basic_string_view(It, End) -> basic_string_view<detail::iter_value<It>>;

/// A piece of text that belongs to somebody else.
using string_view = basic_string_view<char>;
using wstring_view = basic_string_view<wchar_t>;
#ifdef __cpp_char8_t
using u8string_view = basic_string_view<char8_t>;
#endif
using u16string_view = basic_string_view<char16_t>;
using u32string_view = basic_string_view<char32_t>;

namespace detail {
/// The hash of a text of one of the five types of characters.
template <class Text, bool = is_character<typename Text::value_type>>
struct hash_of_text : no_hash {};
template <class Text> struct hash_of_text<Text, true> {
  [[nodiscard]] constexpr size_t operator()(const Text &text) const noexcept {
    return detail::hash_text(text.data(), text.size());
  }
};
} // namespace detail
template <class Char>
struct hash<basic_string_view<Char, char_traits<Char>>>
    : detail::hash_of_text<basic_string_view<Char, char_traits<Char>>> {};

inline namespace literals {
inline namespace string_view_literals {
HEADSTART_LITERALS_ON
// NOLINTBEGIN(bugprone-macro-parentheses): they are types.
#define HEADSTART_LITERAL(type, Char)                                          \
  [[nodiscard]] constexpr type operator""sv(const Char *text,                  \
                                            size_t size) noexcept {            \
    return {text, size};                                                       \
  }                                                                            \
  static_assert(true)
// NOLINTEND(bugprone-macro-parentheses)
/// "text"sv is a string_view. `using namespace hs::literals;` brings it.
HEADSTART_LITERAL(string_view, char);
#if HEADSTART_TEXT_PARAMETERS
template <detail::literal Text>
[[nodiscard]] constexpr auto operator""sv() noexcept {
  return basic_string_view<typename decltype(Text)::char_type>(Text.text,
                                                               Text.size);
}
#else
HEADSTART_LITERAL(wstring_view, wchar_t);
#ifdef __cpp_char8_t
HEADSTART_LITERAL(u8string_view, char8_t);
#endif
HEADSTART_LITERAL(u16string_view, char16_t);
HEADSTART_LITERAL(u32string_view, char32_t);
#endif
#undef HEADSTART_LITERAL
HEADSTART_LITERALS_OFF
} // namespace string_view_literals
} // namespace literals

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
