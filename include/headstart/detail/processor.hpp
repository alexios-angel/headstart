#ifndef HEADSTART_DETAIL_PROCESSOR_HPP
#define HEADSTART_DETAIL_PROCESSOR_HPP

/// \file
/// The processor. Each of these files is empty in a program for another one, so
/// a new one is a file with the same names, and a line here.

#include "../arch/arm64.hpp"
#include "../arch/armv7.hpp"
#include "../arch/i386.hpp"
#include "../arch/ppc64le.hpp"
#include "../arch/riscv64.hpp"
#include "../arch/s390x.hpp"
#include "../arch/x86_64.hpp"

// This one is for a compiler. The others needn't even read it.
#if HEADSTART_MSVC
#include "../arch/msvc.hpp"
#endif

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::arch {

#ifdef HEADSTART_ENTRY
template <class T> long word(T value) { return static_cast<long>(value); }
template <class T> long word(T *place) { return reinterpret_cast<long>(place); }

/// Asks Linux with up to six numbers and addresses, and asks again if a signal
/// has come in between. An answer from -4095 to -1 is an error.
template <class... T> long call(long number, T... with) {
  const long words[6] = {arch::word(with)...};
  long answer = -4;
  while (answer == -4) {
    answer = arch::system_call(number, words);
  }
  return answer;
}
#elif !HEADSTART_MSVC
/// Waits a moment on a processor that has no file here yet.
inline void relax() noexcept { __asm__ volatile(""); }
#endif

} // namespace detail::arch
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
