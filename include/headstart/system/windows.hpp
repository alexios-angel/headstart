#ifndef HEADSTART_SYSTEM_WINDOWS_HPP
#define HEADSTART_SYSTEM_WINDOWS_HPP

#include "../detail/c_library.hpp"
#include "../detail/processor.hpp"
#include "../detail/system_types.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Windows since version 8, as Microsoft's "Windows API index" describes it.
/// Files are missing so far, and so is a form of this for cl.exe.

#if defined(_WIN32) && !HEADSTART_MSVC
#define HEADSTART_KNOWS_SYSTEM 1

struct HINSTANCE__;
struct _FILETIME;
struct _OVERLAPPED;
union _LARGE_INTEGER;

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::system {

using any_function = long long __stdcall();
// They are declared as in <windows.h>, so a program may read that header, too.
#define HEADSTART_WINDOWS(result) __declspec(dllimport) result __stdcall
extern "C" {
HEADSTART_WINDOWS(void *) GetStdHandle(unsigned long);
HEADSTART_WINDOWS(int)
WriteFile(void *, const void *, unsigned long, unsigned long *, _OVERLAPPED *);
HEADSTART_WINDOWS(void *)
VirtualAlloc(void *, size_t, unsigned long, unsigned long);
HEADSTART_WINDOWS(int) VirtualFree(void *, size_t, unsigned long);
HEADSTART_WINDOWS(int) QueryPerformanceCounter(_LARGE_INTEGER *);
HEADSTART_WINDOWS(int) QueryPerformanceFrequency(_LARGE_INTEGER *);
HEADSTART_WINDOWS(void) GetSystemTimePreciseAsFileTime(_FILETIME *);
HEADSTART_WINDOWS(int) SwitchToThread();
HEADSTART_WINDOWS(HINSTANCE__ *) GetModuleHandleW(const wchar_t *);
HEADSTART_WINDOWS(any_function *) GetProcAddress(HINSTANCE__ *, const char *);
HEADSTART_WINDOWS(unsigned long) GetLastError();
}
#undef HEADSTART_WINDOWS

// This one is in the C library, and in start.hpp for a program without one.
[[noreturn]] void end_program(int status) HEADSTART_FROM_C(exit);

using file = void *;
/// 0 for the standard input, 1 for the output and 2 for errors.
inline file standard_file(int number) {
  return GetStdHandle(static_cast<unsigned long>(-10 - number));
}
inline answer write_some(file to, const void *from, size_t size) {
  const auto part =
      static_cast<unsigned long>(size < 0x7fffffff ? size : 0x7fffffff);
  unsigned long done = 0;
  // Each failure is POSIX's error of input and output so far.
  return WriteFile(to, from, part, &done, nullptr) != 0 ? answer(done) : -5;
}

/// Memory full of zeros, or nullptr.
inline void *get_pages(size_t size) {
  return VirtualAlloc(nullptr, size, 0x3000, 4);
}
/// Gives back all that one get_pages() gave.
inline void give_pages_back(void *p, size_t) { VirtualFree(p, 0, 0x8000); }

/// Nanoseconds since 1970, or on a clock that never goes back.
inline long long time_now(bool steady) {
  if (steady) {
    long long now = 0;
    long long second = 1;
    QueryPerformanceCounter(reinterpret_cast<_LARGE_INTEGER *>(&now));
    QueryPerformanceFrequency(reinterpret_cast<_LARGE_INTEGER *>(&second));
    return (now / second * 1000000000) + (now % second * 1000000000 / second);
  }
  // Windows counts from 1601 in steps of 100 nanoseconds.
  unsigned long now[2] = {};
  GetSystemTimePreciseAsFileTime(reinterpret_cast<_FILETIME *>(now));
  return ((now[1] * 0x100000000LL) + now[0] - 116444736000000000LL) * 100;
}

/// Functions for threads that sleep at an address. kernel32.lib doesn't have
/// them, and nobody should have to name another library to the linker. So they
/// are looked up by name, in the library where that of Microsoft looks, too.
template <class Function>
Function *find_function(const char *name, Function *&known) {
  Function *found = __atomic_load_n(&known, __ATOMIC_RELAXED);
  if (found == nullptr) {
    found = reinterpret_cast<Function *>(GetProcAddress(
        GetModuleHandleW(L"api-ms-win-core-synch-l1-2-0.dll"), name));
    __atomic_store_n(&known, found, __ATOMIC_RELAXED);
  }
  return found;
}
using wait_function = int __stdcall(const volatile void *, const void *, size_t,
                                    unsigned long);
using wake_function = void __stdcall(const void *);
inline wait_function *wait_on_address = nullptr;
inline wake_function *wake_one = nullptr;
inline wake_function *wake_all = nullptr;

/// Sleeps while the value is there, until somebody wakes it, or without a
/// reason. Says false when the time is over: nanoseconds, or -1 for no limit.
inline bool wait_while(const int *place, int value, long long most) {
  // No limit is a very long one, and three weeks are enough at once.
  const auto limit = static_cast<unsigned long long>(most);
  const unsigned long long rounded = (limit / 1000000) + 1;
  const auto part =
      static_cast<unsigned long>(rounded < 0x70000000 ? rounded : 0x70000000);
  const long long begin = system::time_now(true);
  // Windows may be a little early.
  return system::find_function("WaitOnAddress", wait_on_address)(
             place, &value, sizeof(int), part) != 0 ||
         GetLastError() != 1460 ||
         static_cast<unsigned long long>(system::time_now(true) - begin) <
             limit;
}
inline void wake(const int *place, bool everybody) {
  (everybody ? system::find_function("WakeByAddressAll", wake_all)
             : system::find_function("WakeByAddressSingle", wake_one))(place);
}
inline void give_way() { SwitchToThread(); }

} // namespace detail::system
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
