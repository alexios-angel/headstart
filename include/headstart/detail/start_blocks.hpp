#ifndef HEADSTART_DETAIL_START_BLOCKS_HPP
#define HEADSTART_DETAIL_START_BLOCKS_HPP

#include "core.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Blocks of bytes in a program without a C library. start.hpp makes memcpy()
/// and its relatives of these, so nothing here may be a loop that the compiler
/// takes for one of them.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

/// A T at any address, whatever is there.
template <class T> struct __attribute__((__packed__, __may_alias__)) loose {
  T value;
};
template <class T> const loose<T> &at(const char *place) {
  return *reinterpret_cast<const loose<T> *>(place);
}
template <class T> loose<T> &at(char *place) {
  return *reinterpret_cast<loose<T> *>(place);
}
using bytes_16 = unsigned long long __attribute__((__vector_size__(16)));

/// In a loop it keeps the compiler from making one call of all rounds.
inline void keep_loop() { __asm__ volatile("" : : : "memory"); }

/// Copies as many bytes as a T has, or up to twice as many. Everything is read
/// before something is written, so the places may overlap.
template <class T> void copy_ends(char *to, const char *from, size_t size) {
  const T first = start::at<T>(from).value;
  const T last = start::at<T>(from + size - sizeof(T)).value;
  start::at<T>(to).value = first;
  start::at<T>(to + size - sizeof(T)).value = last;
}
inline void copy(char *to, const char *from, size_t size) {
  if (size > 32) {
    const bytes_16 first = start::at<bytes_16>(from).value;
    const bytes_16 last = start::at<bytes_16>(from + size - 16).value;
    const bool forwards =
        reinterpret_cast<size_t>(to) - reinterpret_cast<size_t>(from) >= size;
    for (size_t done = 16; done < size; done += 16) {
      const size_t now = forwards ? done - 16 : size - done;
      start::at<bytes_16>(to + now).value =
          start::at<bytes_16>(from + now).value;
      start::keep_loop();
    }
    start::at<bytes_16>(forwards ? to + size - 16 : to).value =
        forwards ? last : first;
  } else if (size >= 16) {
    start::copy_ends<bytes_16>(to, from, size);
  } else if (size >= 8) {
    start::copy_ends<unsigned long long>(to, from, size);
  } else if (size >= 4) {
    start::copy_ends<unsigned>(to, from, size);
  } else if (size >= 2) {
    start::copy_ends<unsigned short>(to, from, size);
  } else if (size == 1) {
    *to = *from;
  }
}

/// Fills as many bytes as a T has, or up to twice as many.
template <class T> void fill_ends(char *to, const T &all, size_t size) {
  start::at<T>(to).value = all;
  start::at<T>(to + size - sizeof(T)).value = all;
}
inline void fill(char *to, unsigned char value, size_t size) {
  const unsigned long long all = value * 0x0101010101010101ULL;
  const bytes_16 twice = {all, all};
  if (size >= 16) {
    for (size_t now = 16; now < size; now += 16) {
      start::at<bytes_16>(to + now - 16).value = twice;
      start::keep_loop();
    }
    start::at<bytes_16>(to + size - 16).value = twice;
  } else if (size >= 8) {
    start::fill_ends(to, all, size);
  } else if (size >= 4) {
    start::fill_ends(to, static_cast<unsigned>(all), size);
  } else if (size >= 2) {
    start::fill_ends(to, static_cast<unsigned short>(all), size);
  } else if (size == 1) {
    *to = static_cast<char>(value);
  }
}

/// Negative, 0 or positive, as the first bytes that differ.
inline int compare(const char *a, const char *b, size_t size) {
  using eight = unsigned long long;
  size_t same = 0;
  while (size - same >= 8 &&
         start::at<eight>(a + same).value == start::at<eight>(b + same).value) {
    same += 8;
  }
  int difference = 0;
  for (; same < size && difference == 0; ++same) {
    difference = static_cast<unsigned char>(a[same]) -
                 static_cast<unsigned char>(b[same]);
  }
  return difference;
}
/// Whether none of eight bytes has this value. If one has, the same byte of
/// `other` is 0.
inline bool lack(const char *eight, unsigned char value) {
  constexpr unsigned long long ones = 0x0101010101010101ULL;
  const unsigned long long other =
      start::at<unsigned long long>(eight).value ^ (value * ones);
  return ((other - ones) & ~other & (ones << 7U)) == 0;
}
/// The first byte with this value, or nullptr. It looks at eight at once, but
/// only from an aligned address: such a block is never in a page that isn't
/// there, even if nothing is behind the byte that it finds.
inline const char *find(const char *from, unsigned char value, size_t size) {
  size_t at = 0;
  while (at < size && static_cast<unsigned char>(from[at]) != value) {
    ++at;
    while (reinterpret_cast<size_t>(from + at) % 8 == 0 && at + 8 <= size &&
           start::lack(from + at, value)) {
      at += 8;
    }
  }
  return at < size ? from + at : nullptr;
}
inline size_t length(const char *text) {
  size_t size = 0;
  while (text[size] != '\0') {
    ++size;
    start::keep_loop();
  }
  return size;
}

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
