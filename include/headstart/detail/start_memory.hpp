#ifndef HEADSTART_DETAIL_START_MEMORY_HPP
#define HEADSTART_DETAIL_START_MEMORY_HPP

#include "start_steps.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The memory behind `new` in a program without a C library.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

/// What stands in front of each block. A block has 2^power bytes with it.
struct alignas(16) block {
  size_t power;
  block *next; // while nobody uses it
};

/// All memory of the program. A block that is given back waits in a list until
/// somebody wants one of the same size. As sizes are powers of two, that is
/// soon. All threads share one lock, and the system gets nothing back before
/// the program ends: such a program is small.
class heap {
public:
  /// A block for so many bytes, or nullptr. Its address is a multiple of 16.
  void *get(size_t size) {
    if (size > most) {
      return nullptr;
    }
    const size_t power = power_for(size + sizeof(block));
    lock_.lock();
    block *made = free_[power];
    if (made != nullptr) {
      free_[power] = made->next;
    } else {
      made = cut(size_t{1} << power);
    }
    lock_.unlock();
    if (made == nullptr) {
      return nullptr;
    }
    made->power = power;
    return made + 1;
  }
  void give_back(void *place) {
    if (place == nullptr) {
      return;
    }
    block *const made = static_cast<block *>(place) - 1;
    lock_.lock();
    made->next = free_[made->power];
    free_[made->power] = made;
    lock_.unlock();
  }

  /// The same for an address that is a multiple of more than 16. Where the
  /// block really begins stands in front of it.
  void *get_aligned(size_t size, size_t alignment) {
    if (size > most || alignment > most) {
      return nullptr;
    }
    void *const made = get(size + alignment);
    if (made == nullptr) {
      return nullptr;
    }
    const size_t skipped =
        alignment - (reinterpret_cast<size_t>(made) & (alignment - 1));
    auto **const place =
        reinterpret_cast<void **>(static_cast<char *>(made) + skipped);
    place[-1] = made;
    return static_cast<void *>(place);
  }
  void give_back_aligned(void *place) {
    if (place != nullptr) {
      give_back(static_cast<void **>(place)[-1]);
    }
  }

private:
  static constexpr size_t bits = 8 * sizeof(size_t);
  static constexpr size_t most = size_t{1} << (bits - 3);
  static constexpr size_t usual_pages = size_t{1} << 20U;

  /// The least power of two that is enough.
  static size_t power_for(size_t size) {
    return bits - static_cast<size_t>(
                      sizeof(size_t) == sizeof(long long)
                          ? __builtin_clzll(size - 1)
                          : __builtin_clz(static_cast<unsigned>(size - 1)));
  }
  /// Memory that nobody has used so far.
  block *cut(size_t size) {
    if (size > usual_pages / 4) {
      return static_cast<block *>(system::get_pages(size));
    }
    if (size > left_) {
      next_ = static_cast<char *>(system::get_pages(usual_pages));
      left_ = next_ == nullptr ? 0 : usual_pages;
      if (next_ == nullptr) {
        return nullptr;
      }
    }
    char *const place = next_;
    next_ += size;
    left_ -= size;
    return reinterpret_cast<block *>(place);
  }

  busy_lock lock_;
  block *free_[bits] = {};
  char *next_ = nullptr;
  size_t left_ = 0;
};
inline heap program_memory;

/// What `new` does if there may be nothing: without a C++ library nobody could
/// catch an exception.
inline void *need(void *place) {
  if (place == nullptr) {
    HEADSTART_ABORT("there is no memory left");
  }
  return place;
}

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
