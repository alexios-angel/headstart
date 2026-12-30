#ifndef HEADSTART_SYSTEM_WINDOWS_HPP
#define HEADSTART_SYSTEM_WINDOWS_HPP

#include "../detail/c_library.hpp"
#include "../detail/processor.hpp"
#include "../detail/system_types.hpp"
#include "windows_folders.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Windows since version 8 with 64 bits, as Microsoft's "Windows API index"
/// describes it. A form of this for cl.exe is missing so far.

#if defined(_WIN64) && !HEADSTART_MSVC
#define HEADSTART_KNOWS_SYSTEM 1

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::system {

// This one is in the C library, and in start.hpp for a program without one.
[[noreturn]] void end_program(int status) HEADSTART_FROM_C(exit);

// Every program has the library of these. They have names of ours, because the
// program may read <windows.h>, too.
void *map(void *, size_t, unsigned what, unsigned use)
    HEADSTART_FROM_C(VirtualAlloc);
int unmap(void *, size_t, unsigned what) HEADSTART_FROM_C(VirtualFree);
int read_clock(long long *) HEADSTART_FROM_C(QueryPerformanceCounter);
int steps_in_a_second(long long *) HEADSTART_FROM_C(QueryPerformanceFrequency);
void read_date(long long *) HEADSTART_FROM_C(GetSystemTimePreciseAsFileTime);
int yield() HEADSTART_FROM_C(SwitchToThread);
void *library_in_use(const wchar_t *) HEADSTART_FROM_C(GetModuleHandleW);
void *use_library(const wchar_t *, void *, unsigned how)
    HEADSTART_FROM_C(LoadLibraryExW);
using any_function = long long();
any_function *find(void *library, const char *)
    HEADSTART_FROM_C(GetProcAddress);

/// Memory full of zeros, or nullptr.
inline void *get_pages(size_t size) {
  return system::map(nullptr, size, 0x3000, 4);
}
/// Gives back all that one get_pages() gave.
inline void give_pages_back(void *p, size_t) { system::unmap(p, 0, 0x8000); }

/// Nanoseconds since 1970, or on a clock that never goes back.
inline long long time_now(bool steady) {
  long long now = 0;
  if (steady) {
    long long second = 1;
    system::read_clock(&now);
    system::steps_in_a_second(&second);
    return (now / second * 1000000000) + (now % second * 1000000000 / second);
  }
  // Windows counts from 1601 in steps of 100 nanoseconds.
  system::read_date(&now);
  return (now - 116444736000000000) * 100;
}

/// Gives as many random bytes as it says.
inline answer random_bytes(void *to, size_t size) {
  using fill = int(void *, size_t);
  auto *const act = reinterpret_cast<fill *>(
      system::find(system::use_library(L"bcryptprimitives.dll", nullptr, 0x800),
                   "ProcessPrng"));
  if (act == nullptr) {
    return -static_cast<int>(errc::function_not_supported);
  }
  act(to, size);
  return static_cast<long long>(size);
}

/// Functions for threads that sleep at an address. kernel32.lib doesn't have
/// them, and nobody should have to name another library to the linker. So they
/// are looked up by name, in the library where that of Microsoft looks, too.
template <class Function>
Function *find_once(const char *name, Function *&known) {
  Function *found = __atomic_load_n(&known, __ATOMIC_RELAXED);
  if (found == nullptr) {
    found = reinterpret_cast<Function *>(system::find(
        system::library_in_use(L"api-ms-win-core-synch-l1-2-0.dll"), name));
    __atomic_store_n(&known, found, __ATOMIC_RELAXED);
  }
  return found;
}
using wait_function = int(const volatile void *, const void *, size_t,
                          unsigned milliseconds);
using wake_function = void(const void *);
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
      static_cast<unsigned>(rounded < 0x70000000 ? rounded : 0x70000000);
  const long long begin = system::time_now(true);
  // Windows may be a little early.
  return system::find_once("WaitOnAddress", wait_on_address)(
             place, &value, sizeof(int), part) != 0 ||
         system::last_error() != 1460 ||
         static_cast<unsigned long long>(system::time_now(true) - begin) <
             limit;
}
inline void wake(const int *place, bool everybody) {
  (everybody ? system::find_once("WakeByAddressAll", wake_all)
             : system::find_once("WakeByAddressSingle", wake_one))(place);
}
inline void give_way() { system::yield(); }

/// What Windows says about the computer.
struct computer {
  unsigned kind, page;
  void *least, *most;
  size_t mask;
  unsigned processors, type, step, version;
};
void look_at(computer *) HEADSTART_FROM_C(GetSystemInfo);
inline int count_processors() {
  computer facts{};
  system::look_at(&facts);
  return static_cast<int>(facts.processors);
}

} // namespace detail::system
} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
