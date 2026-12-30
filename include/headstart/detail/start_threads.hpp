#ifndef HEADSTART_DETAIL_START_THREADS_HPP
#define HEADSTART_DETAIL_START_THREADS_HPP

#include "blocks.hpp"
#include "target.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Thread-local variables in a program without a C library. elf(5) describes
/// the headers of a program, and "ELF Handling For Thread-Local Storage" where
/// the variables are.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

/// Where compilers look for the number that guards the stack, in words from the
/// pointer of a thread. On arm64 and RISC-V they take `stack_guard` instead.
inline constexpr ptrdiff_t guard_place = arch::thread_gap < 0 ? 5 : -2;

/// How the thread-local variables of a program begin, and how far from the
/// pointer of a thread they are.
class thread_image {
public:
  /// Finds them in the headers of the program. The words of a header have the
  /// same order with 32 and with 64 bits, and the alignment is the last one.
  void find(const char *headers, size_t size, size_t count) {
    const auto begin = reinterpret_cast<size_t>(headers);
    size_t moved = 0;  // how far the program is from where it was linked for
    size_t linked = 0; // where its variables would be there
    size_t alignment = 1;
    for (size_t i = 0; i < count; ++i) {
      const auto *header =
          reinterpret_cast<const size_t *>(headers + (size * i));
      const unsigned kind = *reinterpret_cast<const unsigned *>(header);
      if (kind == 6) { // the headers themselves
        moved = begin - header[2];
      } else if (kind == 7) { // the thread-local variables
        linked = header[2];
        filled_ = header[4];
        size_ = header[5];
        alignment = header[(size / sizeof(size_t)) - 1];
      }
    }
    if (size_ != 0) {
      bytes_ = headers + static_cast<ptrdiff_t>(linked + moved - begin);
    }
    const size_t gap = arch::thread_gap;
    distance_ = below ? size_ + ((0 - linked - size_) & (alignment - 1))
                      : gap + ((linked - gap) & (alignment - 1));
    alignment_ = alignment > 64 ? alignment : 64;
  }
  /// How much memory they need for one thread.
  [[nodiscard]] size_t size() const {
    return distance_ + size_ + (2 * alignment_);
  }
  /// Makes them in memory that is full of zeros, and gives the pointer of the
  /// thread. If they are below, it points to itself.
  void *make(void *memory, size_t guard) const {
    auto *pointer =
        static_cast<char *>(memory) + (below ? distance_ : alignment_);
    pointer += (0 - reinterpret_cast<size_t>(pointer)) & (alignment_ - 1);
    detail::copy_bytes(below ? pointer - distance_ : pointer + distance_,
                       bytes_, filled_);
    auto *const words = reinterpret_cast<size_t *>(pointer);
    if (below) {
      words[0] = reinterpret_cast<size_t>(pointer);
    }
    words[guard_place] = guard;
    return pointer;
  }

private:
  static constexpr bool below = arch::thread_gap < 0;
  const char *bytes_ = "";
  size_t filled_ = 0;
  size_t size_ = 0;
  size_t alignment_ = 64;
  size_t distance_ = 0;
};
inline thread_image thread_variables;

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
