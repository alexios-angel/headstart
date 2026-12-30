#ifndef HEADSTART_DETAIL_CONTIGUOUS_HPP
#define HEADSTART_DETAIL_CONTIGUOUS_HPP

#include "arithmetic.hpp"
#include "iterator_traits.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Which ranges are one block of memory. When the program runs, an algorithm
/// may then handle many of its elements at once.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Whether a type is neither a class nor a union: a number, an enumeration or
/// a pointer. An array isn't simple, because nobody can make a copy of it.
template <class T>
inline constexpr bool is_simple = !__is_class(T) && !__is_union(T);
template <class T, size_t Count>
inline constexpr bool is_simple<T[Count]> = false;

/// What std::move makes of an element.
template <class It>
using iter_moved = remove_reference_t<iter_reference<It>> &&;

/// The type of the elements that are side by side behind an iterator. It is
/// void if they aren't, and if they are volatile.
template <class It, bool = level_of<It> == level::contiguous> struct block {
  using value = void;
};
template <class It> struct block<It, true> {
  using value =
      conditional_t<is_volatile_v<remove_reference_t<iter_reference<It>>>, void,
                    iter_value<It>>;
};
template <class It> using block_value = typename block<It>::value;

/// Whether a range can be copied as one block of bytes. From is what each
/// assignment would get.
template <class In, class Out, class From = iter_reference<In>>
inline constexpr bool copies_block =
    is_same_v<block_value<In>, block_value<Out>> &&
    __is_trivially_copyable(block_value<In>) &&
    __is_trivially_assignable(iter_reference<Out>, From);

/// Whether == and < are those of whole numbers. An enumeration may have some of
/// its own.
template <class T>
inline constexpr bool is_whole = is_integer<T> || is_plain_pointer<T>;

/// Whether two values of a type are equal exactly when their bytes are. That
/// isn't so for floating point, whose 0 and -0 are equal.
template <class T>
inline constexpr bool is_equal_as_bytes =
#if HEADSTART_HAS_BUILTIN(__is_trivially_equality_comparable)
    __is_trivially_equality_comparable(T) ||
#endif
    is_whole<T>;
template <> inline constexpr bool is_equal_as_bytes<void> = false;

/// Whether two ranges are blocks that can be compared by their bytes.
template <class A, class B>
inline constexpr bool compares_block =
    is_same_v<block_value<A>, block_value<B>> &&
    is_equal_as_bytes<block_value<A>>;

/// How many bytes some elements have.
template <class T, class Count>
constexpr size_t bytes_of(Count elements) noexcept {
  return static_cast<size_t>(elements) * sizeof(T);
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
