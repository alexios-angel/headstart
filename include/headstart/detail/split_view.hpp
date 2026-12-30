#ifndef HEADSTART_DETAIL_SPLIT_VIEW_HPP
#define HEADSTART_DETAIL_SPLIT_VIEW_HPP

#include "all_view.hpp"
#include "find.hpp"
#include "remembered.hpp"
#include "search.hpp"
#include "single_view.hpp"
#include "subrange.hpp"
#include "view_iterator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The parts of a range between the marks in it: views::split.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {
namespace ranges {

namespace detail_split {
template <class V> inline constexpr bool is_one_value = false;
template <class T> inline constexpr bool is_one_value<single_view<T>> = true;

/// Where a range has a word in it for the first time, or nothing at the end.
template <class It, class S, class Word, class WordEnd>
constexpr subrange<It> find_word(It first, const S &last, Word word,
                                 WordEnd word_end) {
  if constexpr (same_as<It, S> && same_as<Word, WordEnd> &&
                detail::finds_words<It, Word>) {
    // It compares many places at once.
    first = headstart::search(first, last, word, word_end);
    const auto length = static_cast<iter_difference_t<It>>(word_end - word);
    return {first, first == last ? first : first + length};
  } else {
    ranges::equal_to same;
    const auto found =
        detail::find_word(static_cast<It &&>(first), last,
                          static_cast<Word &&>(word), word_end, same);
    return {found.first, found.last};
  }
}
/// The same for one value.
template <class It, class S, class T>
constexpr subrange<It> find_value(It first, const S &last, const T &value) {
  if constexpr (same_as<It, S>) {
    first = headstart::find(static_cast<It &&>(first), last, value);
  } else {
    const auto fits = [&value](auto &&x) {
      return ranges::equal_to()(x, value);
    };
    first = detail::find_answer<true>(static_cast<It &&>(first), last, fits);
  }
  return {first, ranges::next(first, 1, last)};
}
template <class It, class S, class Mark>
constexpr subrange<It> find_mark(It first, const S &last, Mark &mark) {
  if constexpr (is_one_value<remove_cv_t<Mark>>) {
    return detail_split::find_value(static_cast<It &&>(first), last,
                                    *ranges::begin(mark));
  } else {
    const auto found =
        detail_split::find_word(static_cast<It &&>(first), last,
                                ranges::begin(mark), ranges::end(mark));
    // Nothing as a mark is between all elements.
    if (found.begin() != last && ranges::empty(mark)) {
      return {ranges::next(found.begin()), ranges::next(found.end())};
    }
    return found;
  }
}
} // namespace detail_split

/// The parts of a range between the marks in it. Each part is a subrange. If
/// two marks follow one another, there is an empty part between them.
template <forward_range V, forward_range Mark>
  requires view<V> && view<Mark> &&
           indirectly_comparable<iterator_t<V>, iterator_t<Mark>,
                                 ranges::equal_to>
class split_view : public view_interface<split_view<V, Mark>> {
  using part = subrange<iterator_t<V>>;
  class iterator;
  class sentinel;

  HEADSTART_NO_UNIQUE_ADDRESS V base_ = V();
  HEADSTART_NO_UNIQUE_ADDRESS Mark mark_ = Mark();
  detail_view::remembered<part> first_{};

  constexpr part find_mark(iterator_t<V> from) {
    return detail_split::find_mark(static_cast<iterator_t<V> &&>(from),
                                   ranges::end(base_), mark_);
  }

public:
  split_view()
    requires default_initializable<V> && default_initializable<Mark>
  = default;
  constexpr explicit split_view(V base, Mark mark)
      : base_(static_cast<V &&>(base)), mark_(static_cast<Mark &&>(mark)) {}
  template <forward_range R>
    requires constructible_from<V, views::all_t<R>> &&
                 constructible_from<Mark, single_view<range_value_t<R>>>
  constexpr explicit split_view(R &&range, range_value_t<R> mark)
      : base_(views::all(static_cast<R &&>(range))),
        mark_(views::single(static_cast<range_value_t<R> &&>(mark))) {}

  [[nodiscard]] constexpr V base() const &
    requires copy_constructible<V>
  {
    return base_;
  }
  [[nodiscard]] constexpr V base() && { return static_cast<V &&>(base_); }

  // It isn't const, because the first mark has to be found only once.
  [[nodiscard]] constexpr iterator begin() {
    return iterator(*this, ranges::begin(base_), first_.get([this] {
      return find_mark(ranges::begin(base_));
    }));
  }
  [[nodiscard]] constexpr auto end() {
    if constexpr (common_range<V>) {
      return iterator(*this, ranges::end(base_), part());
    } else {
      return sentinel(ranges::end(base_));
    }
  }
};
template <class R, class Mark>
split_view(R &&, Mark &&) -> split_view<views::all_t<R>, views::all_t<Mark>>;
template <forward_range R>
split_view(R &&, range_value_t<R>)
    -> split_view<views::all_t<R>, single_view<range_value_t<R>>>;

template <forward_range V, forward_range Mark>
  requires view<V> && view<Mark> &&
           indirectly_comparable<iterator_t<V>, iterator_t<Mark>,
                                 ranges::equal_to>
class split_view<V, Mark>::iterator
    : public detail_walk::stepping<iterator, range_difference_t<V>,
                                   detail::level::forward,
                                   detail::level::input> {
  split_view *parent_ = nullptr;
  iterator_t<V> current_ = iterator_t<V>();
  part next_mark_{};
  // Behind a mark at the very end there is one more part, with nothing in it.
  bool one_more_ = false;

  friend sentinel;

public:
  using value_type = part;

  iterator() = default;
  constexpr iterator(split_view &view, iterator_t<V> current, part mark)
      : parent_(__builtin_addressof(view)),
        current_(static_cast<iterator_t<V> &&>(current)),
        next_mark_(static_cast<part &&>(mark)) {}

  [[nodiscard]] constexpr iterator_t<V> base() const { return current_; }
  [[nodiscard]] constexpr part operator*() const {
    return part(current_, next_mark_.begin());
  }

  using iterator::stepping::operator++;
  constexpr iterator &operator++() {
    const auto last = ranges::end(parent_->base_);
    current_ = next_mark_.begin();
    one_more_ = false;
    if (current_ != last) {
      current_ = next_mark_.end();
      one_more_ = current_ == last;
      next_mark_ = parent_->find_mark(current_);
    }
    return *this;
  }

  [[nodiscard]] friend constexpr bool operator==(const iterator &a,
                                                 const iterator &b) {
    return a.current_ == b.current_ && a.one_more_ == b.one_more_;
  }
};

/// The end, if the one of the range has another type than its iterators.
template <forward_range V, forward_range Mark>
  requires view<V> && view<Mark> &&
           indirectly_comparable<iterator_t<V>, iterator_t<Mark>,
                                 ranges::equal_to>
class split_view<V, Mark>::sentinel {
  sentinel_t<V> end_ = sentinel_t<V>();

public:
  sentinel() = default;
  constexpr explicit sentinel(sentinel_t<V> end)
      : end_(static_cast<sentinel_t<V> &&>(end)) {}

  [[nodiscard]] friend constexpr bool operator==(const iterator &it,
                                                 const sentinel &last) {
    return last.is_reached_by(it);
  }

private:
  constexpr bool is_reached_by(const iterator &it) const {
    return it.current_ == end_ && !it.one_more_;
  }
};

namespace views {
namespace detail_split {
struct adaptor : detail_pipe::takes_argument<adaptor> {
  using detail_pipe::takes_argument<adaptor>::operator();
  template <viewable_range R, class Mark>
  [[nodiscard]] constexpr auto operator()(R &&range, Mark &&mark) const
      -> decltype(split_view(static_cast<R &&>(range),
                             static_cast<Mark &&>(mark))) {
    return split_view(static_cast<R &&>(range), static_cast<Mark &&>(mark));
  }
};
} // namespace detail_split
/// The parts of a range between the marks in it. A mark is one element, or
/// several in a row:
///
///     for (auto word : text | hs::views::split(' ')) { ... }
inline constexpr detail_split::adaptor split{};
} // namespace views

} // namespace ranges
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
