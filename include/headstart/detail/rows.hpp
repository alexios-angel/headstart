#ifndef HEADSTART_DETAIL_ROWS_HPP
#define HEADSTART_DETAIL_ROWS_HPP

#include "arithmetic.hpp"
#include "blocks.hpp"
#include "contiguous.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Looking at several elements at once, for run time only. A processor compares
/// 16 bytes in one step, and a constant can't.

// A loop that may end at each element spends half of its time on asking whether
// it is at the end. GCC leaves most of these questions out if it is told so.
// Its condition has to be a bool, because GCC 12 to 14 don't find it otherwise.
#if HEADSTART_GCC
#define HEADSTART_UNROLL_NEXT_LOOP _Pragma("GCC unroll 4")
#else
#define HEADSTART_UNROLL_NEXT_LOOP
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Tells clang that it may read all elements of a range, also those behind the
/// one that ends a loop. Then it looks at several of them at once, if it also
/// knows that no element begins in the middle of another one.
template <class It>
HEADSTART_ALWAYS_INLINE constexpr void
may_read_all([[maybe_unused]] const It &first,
             [[maybe_unused]] const It &last) {
#if HEADSTART_HAS_BUILTIN(__builtin_assume_dereferenceable)
  using value = block_value<It>;
  if constexpr (!is_same_v<value, void>) {
    if (!__builtin_is_constant_evaluated() && first != last) {
      const auto *const begin = __builtin_addressof(*first);
      const auto *const end = begin + (last - first);
      __builtin_assume_dereferenceable(begin,
                                       detail::bytes_of<value>(end - begin));
      static_cast<void>(__builtin_assume_aligned(begin, alignof(value)));
      static_cast<void>(__builtin_assume_aligned(end, alignof(value)));
    }
  }
#endif
}
/// An end that isn't an iterator doesn't say where that is.
template <class It, class S>
constexpr void may_read_all(const It & /*first*/, const S & /*last*/) {}

/// Whether a processor may compare several numbers of this type at once.
template <class T>
inline constexpr bool fits_in_rows =
#if HEADSTART_ROWS
    (is_integer<T> || is_one_of<T, float, double>) && sizeof(T) <= 8;
#else
    false;
#endif
template <> inline constexpr bool fits_in_rows<void> = false;

// Without rows nobody calls these two.
template <class T>
const T *find_in_row(const T *first, const T *last, T value) noexcept;
template <class T>
const T *find_word_in_row(const T *first, const T *last, const T *word,
                          size_t length) noexcept;

#if HEADSTART_ROWS
template <size_t Size> struct whole_number {
  using type = typename sized_integer<Size>::without_sign;
};
/// 16 bytes of numbers that are side by side, as one value. An operator does
/// the same with each number, and == gives one with all bits set, or none.
template <class T> struct row {
  using number = typename conditional_t<is_float<T>, type_identity<T>,
                                        whole_number<sizeof(T)>>::type;
  using type __attribute__((__vector_size__(16))) = number;
  static constexpr size_t count = 16 / sizeof(T);
};
template <class T>
HEADSTART_ALWAYS_INLINE typename row<T>::type load_row(const T *from) noexcept {
  typename row<T>::type result;
  detail::copy_bytes(&result, from, sizeof(result));
  return result;
}
/// The same number 16 bytes long.
template <class T>
HEADSTART_ALWAYS_INLINE typename row<T>::type fill_row(T value) noexcept {
  return typename row<T>::type{} + static_cast<typename row<T>::number>(value);
}
/// Whether any bit of a row is set.
template <class Row> HEADSTART_ALWAYS_INLINE bool has_bits(Row bits) noexcept {
  using halves = typename row<unsigned long long>::type;
  const auto both = reinterpret_cast<halves>(bits);
  return (both[0] | both[1]) != 0;
}

/// The first number that is equal to a value, or the end.
template <class T>
const T *find_in_row(const T *first, const T *last, T value) noexcept {
  constexpr ptrdiff_t count = row<T>::count;
  const auto wanted = detail::fill_row(value);
  for (; last - first >= 4 * count; first += 4 * count) {
    if (detail::has_bits((detail::load_row(first) == wanted) |
                         (detail::load_row(first + count) == wanted) |
                         (detail::load_row(first + (2 * count)) == wanted) |
                         (detail::load_row(first + (3 * count)) == wanted))) {
      break;
    }
  }
  for (; last - first >= count; first += count) {
    if (detail::has_bits(detail::load_row(first) == wanted)) {
      break;
    }
  }
  while (first != last && !(*first == value)) {
    ++first;
  }
  return first;
}

/// The first of some places where a word begins, or nullptr.
template <class T>
const T *find_beginning(const T *first, const T *last, const T *word,
                        size_t bytes) noexcept {
  for (; first != last; ++first) {
    if (*first == *word && detail::compare_bytes(first, word, bytes) == 0) {
      return first;
    }
  }
  return nullptr;
}
/// Where a row of whole numbers has a word in it for the first time, or the
/// end. Only where the first and the last letter are right the others are
/// compared, and those two are looked for at many places at once.
template <class T>
const T *find_word_in_row(const T *first, const T *last, const T *word,
                          size_t length) noexcept {
  constexpr ptrdiff_t count = row<T>::count;
  if (static_cast<size_t>(last - first) < length) {
    return last;
  }
  const size_t bytes = length * sizeof(T);
  const auto tail = static_cast<ptrdiff_t>(length) - 1;
  const auto head_wanted = detail::fill_row(*word);
  const auto tail_wanted = detail::fill_row(word[tail]);
  // The word can't begin behind this place.
  const T *const end = last - tail;
  for (; end - first >= count; first += count) {
    if (!detail::has_bits((detail::load_row(first) == head_wanted) &
                          (detail::load_row(first + tail) == tail_wanted))) {
      continue;
    }
    if (const T *const found =
            detail::find_beginning(first, first + count, word, bytes)) {
      return found;
    }
  }
  const T *const found = detail::find_beginning(first, end, word, bytes);
  return found == nullptr ? last : found;
}
#endif

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
