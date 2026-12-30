#ifndef HEADSTART_DETAIL_SPAN_HPP
#define HEADSTART_DETAIL_SPAN_HPP

#include "../cstddef.hpp"
#include "initializer_list.hpp"
#include "iterator_traits.hpp"
#include "pointer_traits.hpp"
#include "raise.hpp"
#include "range_access.hpp"
#include "reverse_iterator.hpp"
#include "stdexcept.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A row of elements that belongs to somebody else.

namespace headstart {
inline namespace HEADSTART_ABI {
template <class T, size_t N> struct array;

/// The extent of a span that finds out its length only when it is made.
inline constexpr size_t dynamic_extent = static_cast<size_t>(-1);

template <class T, size_t Extent = dynamic_extent> class span;

namespace detail {

/// How many elements a span has: a part of its type, or else a number in it.
template <size_t Extent> struct span_length {
  constexpr span_length() noexcept = default;
  constexpr explicit span_length([[maybe_unused]] size_t length) noexcept {
    HEADSTART_EXPECT(length == Extent, "the span has another fixed length");
  }
  static constexpr size_t elements = Extent;
};
template <> struct span_length<dynamic_extent> {
  constexpr span_length() noexcept = default;
  constexpr explicit span_length(size_t length) noexcept : elements(length) {}
  size_t elements = 0;
};

/// Whether elements of one type can be seen as those of another. Only const may
/// be added: a row of a derived class has other distances than one of its base.
template <class From, class T>
inline constexpr bool adds_const = is_convertible_v<From (*)[], T (*)[]>;

/// Whether an extent can become another one, and whether that may go wrong.
template <size_t From, size_t To>
inline constexpr bool may_fit =
    From == To || From == dynamic_extent || To == dynamic_extent;

/// The elements of a range that has data() and size(), but isn't a row or a
/// span, which have constructors of their own.
template <class T> inline constexpr bool knows_its_length = false;
template <class T, size_t N>
inline constexpr bool knows_its_length<array<T, N>> = true;
template <class T, size_t Extent>
inline constexpr bool knows_its_length<span<T, Extent>> = true;
template <class T, size_t N>
inline constexpr bool knows_its_length<T[N]> = true;
template <class Range, class = void> struct row_of {};
template <class Range>
struct row_of<Range,
              void_t<decltype(headstart::data(declval<Range &>())),
                     decltype(headstart::size(declval<Range &>())),
                     enable_if_t<!knows_its_length<remove_cvref_t<Range>>>>> {
  using type =
      remove_reference_t<decltype(*headstart::data(declval<Range &>()))>;
};
/// 0 if a span of T can look at the elements of a range. If the range won't
/// live on, it may only do so if it can't change them.
template <class Range, class T>
using if_row_of =
    enable_if_t<adds_const<typename row_of<Range>::type, T> &&
                    (is_lvalue_reference_v<Range> || is_const_v<T>),
                int>;

template <class It> using element_of = remove_reference_t<iter_reference<It>>;
template <class It, class T>
using if_points_to = enable_if_t<
    level_of<It> == level::contiguous && adds_const<element_of<It>, T>, int>;

} // namespace detail

/// Where a row of elements begins, and how long it is.
///
///     int sum(hs::span<const int> numbers);
///     sum(some_vector);            // or an array, or any other row
///     sum({pointer, 3});
///     hs::span<int, 4> four = row; // a length that is a part of the type
///
/// It is copied as fast as two numbers, or as one if its length is fixed. The
/// elements have to stay as long as somebody looks at them.
template <class T, size_t Extent>
class span : private detail::span_length<Extent> {
  using length = detail::span_length<Extent>;
  static constexpr bool is_fixed = Extent != dynamic_extent;
  template <size_t N>
  using if_fits = enable_if_t<detail::may_fit<N, Extent>, int>;

public:
  using element_type = T;
  using value_type = remove_cv_t<T>;
  using size_type = size_t;
  using difference_type = ptrdiff_t;
  using pointer = T *;
  using const_pointer = const T *;
  using reference = T &;
  using const_reference = const T &;
  using iterator = T *;
  using const_iterator = const T *;
  using reverse_iterator = headstart::reverse_iterator<iterator>;
  using const_reverse_iterator = headstart::reverse_iterator<const_iterator>;
  static constexpr size_t extent = Extent;

  template <size_t N = Extent,
            enable_if_t<N == 0 || N == dynamic_extent, int> = 0>
  constexpr span() noexcept {}
  HEADSTART_EXTENSIONS_ON
  template <class It, detail::if_points_to<It, T> = 0>
  constexpr explicit(is_fixed) span(It first, size_t count)
      : length(count), data_(headstart::to_address(first)) {}
  template <class It, class End, detail::if_points_to<It, T> = 0,
            enable_if_t<!is_convertible_v<End, size_t>, int> = 0>
  constexpr explicit(is_fixed) span(It first, End last)
      : length(static_cast<size_t>(last - first)),
        data_(headstart::to_address(first)) {}
  template <size_t N, if_fits<N> = 0>
  constexpr span(type_identity_t<T> (&row)[N]) noexcept
      : length(N), data_(row) {}
  template <class U, size_t N, if_fits<N> = 0,
            enable_if_t<detail::adds_const<U, T>, int> = 0>
  constexpr span(array<U, N> &row) noexcept : length(N), data_(row.data()) {}
  template <class U, size_t N, if_fits<N> = 0,
            enable_if_t<detail::adds_const<const U, T>, int> = 0>
  constexpr span(const array<U, N> &row) noexcept
      : length(N), data_(row.data()) {}
  template <class Range, detail::if_row_of<Range, T> = 0>
  constexpr explicit(is_fixed) span(Range &&range)
      : length(headstart::size(range)), data_(headstart::data(range)) {}
#if __cplusplus > 202302L
  constexpr explicit(is_fixed) span(std::initializer_list<value_type> list)
    requires(is_const_v<T>)
      : length(list.size()), data_(list.begin()) {}
#endif
  template <class U, size_t N, if_fits<N> = 0,
            enable_if_t<detail::adds_const<U, T>, int> = 0>
  constexpr explicit(is_fixed && N == dynamic_extent)
      span(const span<U, N> &other) noexcept
      : length(other.size()), data_(other.data()) {}
  HEADSTART_EXTENSIONS_OFF

  [[nodiscard]] constexpr T *data() const noexcept { return data_; }
  [[nodiscard]] constexpr size_t size() const noexcept {
    return length::elements;
  }
  [[nodiscard]] constexpr size_t size_bytes() const noexcept {
    return size() * sizeof(T);
  }
  [[nodiscard]] constexpr bool empty() const noexcept { return size() == 0; }

  [[nodiscard]] constexpr T &operator[](size_t index) const noexcept {
    HEADSTART_EXPECT(index < size(), "a span has no such element");
    return data_[index];
  }
  /// The same, but throws out_of_range when it isn't there.
  [[nodiscard]] constexpr T &at(size_t index) const {
    if (index >= size()) {
      detail::raise<out_of_range>("a span has no such element");
    }
    return data_[index];
  }
  [[nodiscard]] constexpr T &front() const noexcept { return (*this)[0]; }
  [[nodiscard]] constexpr T &back() const noexcept {
    return (*this)[size() - 1];
  }

  [[nodiscard]] constexpr iterator begin() const noexcept { return data_; }
  [[nodiscard]] constexpr iterator end() const noexcept {
    return data_ + size();
  }
  [[nodiscard]] constexpr const_iterator cbegin() const noexcept {
    return begin();
  }
  [[nodiscard]] constexpr const_iterator cend() const noexcept { return end(); }
  [[nodiscard]] constexpr reverse_iterator rbegin() const noexcept {
    return reverse_iterator(end());
  }
  [[nodiscard]] constexpr reverse_iterator rend() const noexcept {
    return reverse_iterator(begin());
  }
  [[nodiscard]] constexpr const_reverse_iterator crbegin() const noexcept {
    return const_reverse_iterator(cend());
  }
  [[nodiscard]] constexpr const_reverse_iterator crend() const noexcept {
    return const_reverse_iterator(cbegin());
  }

  /// Some elements from the front, from the back, or from anywhere. With <> the
  /// length is a part of the new type.
  template <size_t Count>
  [[nodiscard]] constexpr span<T, Count> first() const noexcept {
    static_assert(Count <= Extent, "a span hasn't so many elements");
    return cut<Count>(0, Count);
  }
  template <size_t Count>
  [[nodiscard]] constexpr span<T, Count> last() const noexcept {
    static_assert(Count <= Extent, "a span hasn't so many elements");
    return cut<Count>(size() - Count, Count);
  }
  template <size_t Offset, size_t Count = dynamic_extent>
  [[nodiscard]] constexpr auto subspan() const noexcept {
    static_assert(Offset <= Extent, "a span hasn't so many elements");
    static_assert(Count == dynamic_extent || !is_fixed ||
                      Count <= Extent - Offset,
                  "a span hasn't so many elements");
    constexpr size_t rest = is_fixed ? Extent - Offset : dynamic_extent;
    return cut<Count != dynamic_extent ? Count : rest>(
        Offset, Count != dynamic_extent ? Count : size() - Offset);
  }
  [[nodiscard]] constexpr span<T> first(size_t count) const noexcept {
    return cut<dynamic_extent>(0, count);
  }
  [[nodiscard]] constexpr span<T> last(size_t count) const noexcept {
    return cut<dynamic_extent>(size() - count, count);
  }
  [[nodiscard]] constexpr span<T>
  subspan(size_t offset, size_t count = dynamic_extent) const noexcept {
    return cut<dynamic_extent>(
        offset, count != dynamic_extent ? count : size() - offset);
  }

private:
  template <size_t N>
  constexpr span<T, N> cut(size_t offset, size_t count) const noexcept {
    HEADSTART_EXPECT(offset <= size() && count <= size() - offset,
                     "a span hasn't so many elements");
    return span<T, N>(data_ + offset, count);
  }

  T *data_ = nullptr;
};

template <class It, class EndOrCount>
span(It, EndOrCount) -> span<detail::element_of<It>>;
template <class T, size_t N> span(T (&)[N]) -> span<T, N>;
template <class T, size_t N> span(array<T, N> &) -> span<T, N>;
template <class T, size_t N> span(const array<T, N> &) -> span<const T, N>;
template <class Range>
span(Range &&) -> span<typename detail::row_of<Range>::type>;

/// The bytes behind the elements. No constant can look at them.
template <class T, size_t Extent>
[[nodiscard]] span<const byte, Extent == dynamic_extent ? dynamic_extent
                                                        : sizeof(T) * Extent>
as_bytes(span<T, Extent> row) noexcept {
  return span<const byte,
              Extent == dynamic_extent ? dynamic_extent : sizeof(T) * Extent>(
      reinterpret_cast<const byte *>(row.data()), row.size_bytes());
}
template <class T, size_t Extent, enable_if_t<!is_const_v<T>, int> = 0>
[[nodiscard]] span<byte, Extent == dynamic_extent ? dynamic_extent
                                                  : sizeof(T) * Extent>
as_writable_bytes(span<T, Extent> row) noexcept {
  return span<byte,
              Extent == dynamic_extent ? dynamic_extent : sizeof(T) * Extent>(
      reinterpret_cast<byte *>(row.data()), row.size_bytes());
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
