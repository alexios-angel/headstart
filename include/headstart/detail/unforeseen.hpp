#ifndef HEADSTART_DETAIL_UNFORESEEN_HPP
#define HEADSTART_DETAIL_UNFORESEEN_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Choices that nobody can foresee, such as the way of a search. A processor
/// guesses how a branch goes. Here it would be wrong half of the time, and lose
/// about 15 steps each time. So these make no branch.
///
/// They are slower than a branch if the answers follow a pattern. Sorting is
/// such a case, because much of what is sorted is nearly in order already.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The first pointer if the condition holds, otherwise the second one.
template <class T>
[[nodiscard]] HEADSTART_ALWAYS_INLINE constexpr T *unforeseen(bool holds, T *a,
                                                              T *b) noexcept {
#ifdef __clang__
  // It has to be told, and can't be while compiling.
  if (!is_constant_evaluated()) {
    // NOLINTNEXTLINE(readability-implicit-bool-conversion): it looks here.
    return __builtin_unpredictable(holds) ? a : b;
  }
#elif defined(__GNUC__)
  // It makes a branch of a choice, whatever it is told, but none of arithmetic.
  if (!is_constant_evaluated()) {
    using bits = __UINTPTR_TYPE__;
    const auto other = reinterpret_cast<bits>(b);
    const bits difference = reinterpret_cast<bits>(a) ^ other;
    const bits mask = bits{0} - static_cast<bits>(holds);
    return reinterpret_cast<T *>(other ^ (difference & mask));
  }
#endif
  return holds ? a : b;
}
/// Has a value loaded before the choice that it is a part of. Then only the
/// choice waits for the answer, and not the memory. GCC does so anyway.
template <class T>
[[nodiscard]] HEADSTART_CONSTEXPR20 T *load_now(T *value) noexcept {
#ifdef __clang__
  if (!is_constant_evaluated()) {
    // NOLINTNEXTLINE(portability-no-assembler): it has no instruction.
    __asm__("" : "+r"(value));
  }
#endif
  return value;
}
/// A value of which the compiler doesn't know any more where it comes from. It
/// makes one jump of a < b and a == b, for which a guess is wrong too often,
/// but two of a < b and a == hidden(b), of which one is rarely wrong.
template <class T>
[[nodiscard]] HEADSTART_CONSTEXPR20 T hidden(T value) noexcept {
#ifdef __GNUC__
  if (!is_constant_evaluated()) {
    // NOLINTNEXTLINE(portability-no-assembler): it has no instruction.
    __asm__("" : "+r"(value));
  }
#endif
  return value;
}
/// This number if the condition holds, otherwise 0.
[[nodiscard]] HEADSTART_ALWAYS_INLINE constexpr size_t
unforeseen(bool holds, size_t number) noexcept {
#ifdef __clang__
  if (!is_constant_evaluated()) {
    // NOLINTNEXTLINE(readability-implicit-bool-conversion): it looks here.
    return __builtin_unpredictable(holds) ? number : 0;
  }
#endif
  return static_cast<size_t>(holds) * number;
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
