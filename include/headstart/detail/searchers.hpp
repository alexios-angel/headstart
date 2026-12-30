#ifndef HEADSTART_DETAIL_SEARCHERS_HPP
#define HEADSTART_DETAIL_SEARCHERS_HPP

#include "hash.hpp"
#include "iterator_traits.hpp"
#include "operations.hpp"
#include "pair.hpp"
#include "search.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Objects that look for one word in many texts. search() takes one of them.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Compares a word from its end to its beginning. Where it doesn't fit, it
/// moves on by as far as the last element of that part of the text is away from
/// the end of the word. So most of a long text is never looked at. How far that
/// is stands in a table with one row for each of 256 kinds of hashes.
template <class It, class Hash, class Same> class skipping_searcher {
public:
  /// Where the word is, as two iterators, or twice the end.
  template <class Text>
  [[nodiscard]] constexpr pair<Text, Text> operator()(Text first,
                                                      Text last) const {
    if (length_ == 0) {
      return {first, first};
    }
    while (last - first >= length_) {
      if (is_at(first)) {
        return {first, first + length_};
      }
      first += steps_[kind_of(first[length_ - 1])];
    }
    return {last, last};
  }

protected:
  constexpr skipping_searcher(It first, It last, Hash hash, Same same)
      : word_(first), length_(last - first), hash_(static_cast<Hash &&>(hash)),
        same_(static_cast<Same &&>(same)) {
    for (length &step : steps_) {
      step = length_;
    }
    for (length i = 0; i < length_ - 1; ++i) {
      steps_[kind_of(first[i])] = length_ - 1 - i;
    }
  }

private:
  using length = iter_difference<It>;

  template <class T> [[nodiscard]] constexpr size_t kind_of(const T &t) const {
    return static_cast<size_t>(hash_(t)) % 256;
  }
  template <class Text> [[nodiscard]] constexpr bool is_at(Text place) const {
    length i = length_;
    while (i > 0 && same_(word_[i - 1], place[i - 1])) {
      --i;
    }
    return i == 0;
  }

  It word_;
  length length_;
  length steps_[256] = {};
  HEADSTART_NO_UNIQUE_ADDRESS Hash hash_;
  HEADSTART_NO_UNIQUE_ADDRESS Same same_;
};
} // namespace detail

/// Looks for a word in the way of search().
template <class It, class Same = equal_to<>> class default_searcher {
public:
  constexpr default_searcher(It first, It last, Same same = Same())
      : first_(first), last_(last), same_(static_cast<Same &&>(same)) {}

  template <class Text>
  [[nodiscard]] constexpr pair<Text, Text> operator()(Text first,
                                                      Text last) const {
    Same same(same_);
    const auto found = detail::find_word(first, last, first_, last_, same);
    return {found.first, found.last};
  }

private:
  It first_;
  It last_;
  HEADSTART_NO_UNIQUE_ADDRESS Same same_;
};

/// Looks for a word in long texts without looking at each element of them.
/// boyer_moore_horspool_searcher does the same: with a second table, this one
/// would only be faster for words that repeat themselves.
template <class It, class Hash = hash<detail::iter_value<It>>,
          class Same = equal_to<>>
class boyer_moore_searcher : public detail::skipping_searcher<It, Hash, Same> {
public:
  constexpr boyer_moore_searcher(It first, It last, Hash hash = Hash(),
                                 Same same = Same())
      : detail::skipping_searcher<It, Hash, Same>(first, last,
                                                  static_cast<Hash &&>(hash),
                                                  static_cast<Same &&>(same)) {}
};
template <class It, class Hash = hash<detail::iter_value<It>>,
          class Same = equal_to<>>
class boyer_moore_horspool_searcher
    : public detail::skipping_searcher<It, Hash, Same> {
public:
  constexpr boyer_moore_horspool_searcher(It first, It last, Hash hash = Hash(),
                                          Same same = Same())
      : detail::skipping_searcher<It, Hash, Same>(first, last,
                                                  static_cast<Hash &&>(hash),
                                                  static_cast<Same &&>(same)) {}
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
