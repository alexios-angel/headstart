#ifndef HEADSTART_SYSTEM_LINUX_THREADS_HPP
#define HEADSTART_SYSTEM_LINUX_THREADS_HPP

#include "../detail/target.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Threads of a program without a C library on Linux. clone(2) begins them, and
/// pthreads(7) has what is expected of the functions at the end.

#if defined(__linux__) && defined(HEADSTART_ENTRY)
#include "../detail/construct.hpp"
#include "../detail/start_thread_state.hpp"
#include "../detail/start_threads.hpp"

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

/// How much stack a thread has, as in other programs. Only what it uses is
/// really there. Nobody may touch what is below, so a thread that needs more
/// ends the program instead of writing into something else.
inline constexpr size_t stack_size = size_t{8} << 20U;
inline constexpr size_t gap_size = size_t{64} << 10U;

/// In the memory of a thread come first the gap and the stack, then what is
/// known about it, and then its thread-local variables.
inline size_t memory_size() {
  return gap_size + stack_size + sizeof(thread_state) + thread_variables.size();
}
inline void give_back(thread_state *thread) {
  system::give_pages_back(reinterpret_cast<char *>(thread) - stack_size -
                              gap_size,
                          start::memory_size());
}
inline thread_state *make_thread() {
  auto *const memory =
      static_cast<char *>(system::get_pages(start::memory_size()));
  if (memory == nullptr) {
    return nullptr;
  }
  // A stack without its gap could grow into other memory.
  if (system::call(system::calls.mprotect, memory, gap_size, 0) < 0) {
    system::give_pages_back(memory, start::memory_size());
    return nullptr;
  }
  auto *const made = detail::make(
      reinterpret_cast<thread_state *>(memory + gap_size + stack_size));
  made->pointer = thread_variables.make(made + 1, stack_guard);
  return made;
}

/// Calls clone() with these arguments, and only returns in the old thread. The
/// new one goes on in begin_thread(). Processors don't agree on which of the
/// last two is which, so both are the same.
long clone_thread(long how, void *stack, long number, int *alive,
                  int *alive_again) __asm__("headstart_clone");

[[noreturn]] __attribute__((__noinline__)) inline void
run_thread(thread_state &me) {
  current = &me;
  me.with = me.run(me.with);
  me.end();
  system::call(system::calls.exit, 0);
  HEADSTART_ABORT("a thread has ended");
}
/// The first function of a thread. Its stack begins at what is known about it.
[[noreturn]] void
begin_thread(thread_state *) __asm__("headstart_begin_thread");
HEADSTART_UNGUARDED HEADSTART_KEPT void begin_thread(thread_state *me) {
  arch::set_thread_pointer(me->pointer);
  start::run_thread(*me);
}

} // namespace detail::start

namespace detail::threads {

HEADSTART_KEPT int begin(size_t *made, const void *, void *(*run)(void *),
                         void *with) {
  start::nobody_joins.give_back_the_dead(start::give_back);
  start::thread_state *const thread = start::make_thread();
  if (thread == nullptr) {
    return static_cast<int>(errc::resource_unavailable_try_again);
  }
  thread->run = run;
  thread->with = with;
  // It shares all with this thread, and Linux writes 0 to `alive` at its end.
  const long answer = start::clone_thread(0x250f00, thread, system::calls.clone,
                                          &thread->alive, &thread->alive);
  if (answer < 0) {
    start::give_back(thread);
    return static_cast<int>(-answer);
  }
  *made = reinterpret_cast<size_t>(thread);
  return 0;
}
HEADSTART_KEPT int join_for(size_t number, void **result) {
  start::thread_state *const thread = start::state_of(number);
  // This isn't the private kind of wait: Linux wakes with the other kind here.
  while (__atomic_load_n(&thread->alive, __ATOMIC_ACQUIRE) != 0) {
    system::call(system::calls.futex, &thread->alive, 0, 1, 0);
  }
  if (result != nullptr) {
    *result = thread->with;
  }
  start::give_back(thread);
  return 0;
}

} // namespace detail::threads
} // namespace HEADSTART_ABI
} // namespace headstart

__asm__(".pushsection .text\n.globl headstart_clone\n.hidden headstart_clone\n"
        ".type headstart_clone, STT_FUNC\nheadstart_clone:\n" HEADSTART_CLONE
        "\n" HEADSTART_ENTRY(headstart_begin_thread) "\n.popsection\n");
#endif

#endif
