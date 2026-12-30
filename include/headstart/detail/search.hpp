#ifndef HEADSTART_DETAIL_SEARCH_HPP
#define HEADSTART_DETAIL_SEARCH_HPP

#include "advance.hpp"
#include "predicates.hpp"
#include "rows.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Searching for several elements in a row, or for one of several.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {
/// Goes along two ranges while their elements are the same.
template <class A, class AEnd, class B, class BEnd, class Same>
constexpr void skip_same(A &a, const AEnd &a_end, B &b, const BEnd &b_end,
                         Same &same) {
  while (b != b_end && a != a_end && detail::truth(same(*a, *b))) {
    ++a;
    ++b;
  }
}
/// A part of a range.
template <class It> struct part_of {
  It first;
  It last;
};
/// Where a range has a word in it for the first time, or nothing at the end.
template <class It, class S, class Word, class WordEnd, class Same>
constexpr part_of<It> find_word(It first, const S &last, Word word,
                                const WordEnd &word_end, Same &same) {
  for (;; ++first) {
    It at = first;
    Word part = word;
    detail::skip_same(at, last, part, word_end, same);
    if (part == word_end) {
      return {first, at};
    }
    if (at == last) {
      return {at, at}; // What is left is shorter than the word.
    }
  }
}
/// Whether both are blocks of the same whole numbers.
template <class It, class Word>
inline constexpr bool finds_words =
    fits_in_rows<block_value<It>> && is_integer<block_value<It>> &&
    is_same_v<block_value<It>, block_value<Word>>;
/// The same with many places at once. Both have to have an element.
template <class It, class Word>
It find_letters(It first, It last, Word word, Word word_end) {
  const auto *const begin = __builtin_addressof(*first);
  const auto *const found = detail::find_word_in_row(
      begin, begin + (last - first), __builtin_addressof(*word),
      static_cast<size_t>(word_end - word));
  return first + static_cast<iter_difference<It>>(found - begin);
}
/// Where a range has a word in it for the last time, or nothing at the end. It
/// begins to look from behind.
template <class It, class Word, class WordEnd, class Same>
constexpr part_of<It> find_last_word(It first, It last, Word word,
                                     const WordEnd &word_end, Same &same) {
  It at = last;
  for (Word it = word; it != word_end; ++it) {
    if (at == first) {
      return {last, last}; // The word is longer.
    }
    --at;
  }
  for (;; --at) {
    It here = at;
    Word part = word;
    detail::skip_same(here, last, part, word_end, same);
    if (part == word_end) {
      return {at, here};
    }
    if (at == first) {
      return {last, last};
    }
  }
}
/// The same for iterators that have no way back. The word has a letter.
template <class It, class S, class Word, class WordEnd, class Same>
constexpr part_of<It> walk_to_last_word(It first, const S &last, Word word,
                                        const WordEnd &word_end, Same &same) {
  // It stays as far ahead as the word is long. So no place is looked at behind
  // which there isn't room for the word.
  It end = first;
  for (Word it = word; it != word_end; ++it) {
    if (end == last) {
      return {end, end};
    }
    ++end;
  }
  part_of<It> found{end, end};
  for (;; ++first) {
    It at = first;
    Word part = word;
    detail::skip_same(at, last, part, word_end, same);
    if (part == word_end) {
      found = {first, at};
    }
    if (end == last) {
      return found.first == found.last ? part_of<It>{end, end} : found;
    }
    ++end;
  }
}
} // namespace detail

/// Where a range has another one in it for the first time, or the end. Nothing
/// is found at once.
template <class It, class Word, class Same, class... Never>
[[nodiscard]] constexpr It search(It first, It last, Word word, Word word_end,
                                  Same same, detail::never<Never>...) {
  if constexpr (is_same_v<Same, detail::by_equality> &&
                detail::finds_words<It, Word>) {
    if (!__builtin_is_constant_evaluated() && word != word_end) {
      return first == last ? first
                           : detail::find_letters(first, last, word, word_end);
    }
  }
  return detail::find_word(first, last, word, word_end, same).first;
}
template <class It, class Word, class... Never>
[[nodiscard]] constexpr It search(It first, It last, Word word, Word word_end,
                                  detail::never<Never>...) {
  return headstart::search(first, last, word, word_end, detail::by_equality());
}
/// The same with an object that knows how to search, such as default_searcher.
template <class It, class Searcher, class... Never>
[[nodiscard]] constexpr It search(It first, It last, const Searcher &searcher,
                                  detail::never<Never>...) {
  return searcher(first, last).first;
}

/// Where a range has another one in it for the last time, or the end. Nothing
/// is never found.
template <class It, class Word, class Same, class... Never>
[[nodiscard]] constexpr It find_end(It first, It last, Word word, Word word_end,
                                    Same same, detail::never<Never>...) {
  if (word == word_end) {
    return last;
  }
  if constexpr (detail::level_of<It> >= detail::level::bidirectional) {
    return detail::find_last_word(first, last, word, word_end, same).first;
  } else {
    return detail::walk_to_last_word(first, last, word, word_end, same).first;
  }
}
template <class It, class Word, class... Never>
[[nodiscard]] constexpr It find_end(It first, It last, Word word, Word word_end,
                                    detail::never<Never>...) {
  return headstart::find_end(first, last, word, word_end,
                             detail::by_equality());
}

namespace detail {
/// Where the first `count` elements in a row are that pass a test. Each element
/// is asked once at most, and most of them never if `count` is large.
template <class It, class Count, class Test>
constexpr It find_run(It first, It last, Count count, Test test) {
  Count known = 0; // So many of the next elements have passed already.
  while (last - first >= count) {
    Count left = count;
    while (left > known && test(first + static_cast<Count>(left - 1))) {
      --left;
    }
    if (left == known) {
      return first;
    }
    // The element before these has not passed, so a run can only begin here.
    first += left;
    known = static_cast<Count>(count - left);
  }
  return last;
}
/// The same for iterators that can't jump. If there is none, it gives nothing
/// at the end.
template <class It, class S, class Count, class Test>
constexpr part_of<It> walk_to_run(It first, const S &last, const Count count,
                                  Test test) {
  It begin = first;
  Count left = count;
  while (first != last) {
    const bool passes = test(first);
    ++first;
    if (!passes) {
      begin = first;
      left = count;
    } else if (--left == 0) {
      return {begin, first};
    }
  }
  return {first, first};
}
} // namespace detail
/// Where this many elements in a row have the same value for the first time, or
/// the end.
template <class It, class Count, class T, class Same, class... Never>
[[nodiscard]] constexpr It search_n(It first, It last, Count count,
                                    const T &value, Same same,
                                    detail::never<Never>...) {
  const auto wanted = +count;
  if (!(wanted > 0)) {
    return first;
  }
  const auto passes = [&](const It &it) {
    return detail::truth(same(*it, value));
  };
  if constexpr (detail::level_of<It> >= detail::level::random_access) {
    using number = unsigned long long; // size_t may be too small for `wanted`.
    if (static_cast<number>(last - first) < static_cast<number>(wanted)) {
      return last;
    }
    return detail::find_run(
        first, last, static_cast<detail::iter_difference<It>>(wanted), passes);
  } else {
    return detail::walk_to_run(first, last, wanted, passes).first;
  }
}
template <class It, class Count, class T = detail::iter_value<It>,
          class... Never>
[[nodiscard]] constexpr It search_n(It first, It last, Count count,
                                    const T &value, detail::never<Never>...) {
  return headstart::search_n(first, last, count, value, detail::by_equality());
}

/// The first element that is the same as one of another range, or the end.
template <class It, class Other, class Same, class... Never>
[[nodiscard]] constexpr It find_first_of(It first, It last, Other wanted,
                                         Other wanted_end, Same same,
                                         detail::never<Never>...) {
  for (; first != last; ++first) {
    Other it = wanted;
    while (it != wanted_end && !detail::truth(same(*first, *it))) {
      ++it;
    }
    if (it != wanted_end) {
      return first;
    }
  }
  return last;
}
template <class It, class Other, class... Never>
[[nodiscard]] constexpr It find_first_of(It first, It last, Other wanted,
                                         Other wanted_end,
                                         detail::never<Never>...) {
  return headstart::find_first_of(first, last, wanted, wanted_end,
                                  detail::by_equality());
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
