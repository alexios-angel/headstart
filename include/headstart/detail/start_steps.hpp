#ifndef HEADSTART_DETAIL_START_STEPS_HPP
#define HEADSTART_DETAIL_START_STEPS_HPP

#include "target.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What a program without a C library does before main(), and at its end:
/// constructors, destructors, and what atexit() was given.

/// For what only the compiler, the linker or another file asks for.
#define HEADSTART_KEPT __attribute__((__used__)) inline

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail::start {

/// A constructor or a destructor. Each is given what main() is given.
using constructor = void (*)(int, const char *const *, const char *const *);

#ifdef __ELF__
// The linker collects them, and has these names for the begin and the end of
// each list.
#define HEADSTART_STEPS(name, symbol)                                          \
  extern __attribute__((__weak__, __visibility__("hidden")))                   \
  const constructor name[] __asm__(symbol)
HEADSTART_STEPS(first_steps, "__preinit_array_start");
HEADSTART_STEPS(first_steps_end, "__preinit_array_end");
HEADSTART_STEPS(constructors, "__init_array_start");
HEADSTART_STEPS(constructors_end, "__init_array_end");
HEADSTART_STEPS(destructors, "__fini_array_start");
HEADSTART_STEPS(destructors_end, "__fini_array_end");
#undef HEADSTART_STEPS

#endif

/// How many steps are in one of these lists. On Windows some of them are zero.
inline size_t count_steps(const constructor *from, const constructor *to) {
  return (reinterpret_cast<size_t>(to) - reinterpret_cast<size_t>(from)) /
         sizeof(constructor);
}
inline void run_constructors(const constructor *from, const constructor *to,
                             int count, const char *const *arguments,
                             const char *const *variables) {
  const size_t steps = start::count_steps(from, to);
  for (size_t i = 0; i < steps; ++i) {
    if (from[i] != nullptr) {
      from[i](count, arguments, variables);
    }
  }
}
/// The last one is the first.
inline void run_destructors(const constructor *from, const constructor *to) {
  for (size_t left = start::count_steps(from, to); left != 0; --left) {
    if (from[left - 1] != nullptr) {
      from[left - 1](0, nullptr, nullptr);
    }
  }
}

/// A lock for a few steps of work. Threads that find it locked let others run
/// and look again. To sleep they would need more of Windows than each program
/// is linked with.
class busy_lock {
public:
  void lock() {
    while (__atomic_exchange_n(&locked_, true, __ATOMIC_ACQUIRE)) {
      system::give_way();
    }
  }
  void unlock() { __atomic_store_n(&locked_, false, __ATOMIC_RELEASE); }

private:
  bool locked_ = false;
};

/// Something that is done at the end of the program, the last one first.
struct last_step {
  void (*run)(void *);
  void *with;
};
/// A page full of them.
struct last_steps {
  last_step list[255];
  size_t count;
  last_steps *before;
};

class ending {
public:
  /// Says whether there was memory for it.
  bool add(last_step step) {
    lock_.lock();
    if (newest_->count == 255) {
      auto *more =
          static_cast<last_steps *>(system::get_pages(sizeof(last_steps)));
      if (more == nullptr) {
        lock_.unlock();
        return false;
      }
      more->before = newest_;
      newest_ = more;
    }
    newest_->list[newest_->count++] = step;
    lock_.unlock();
    return true;
  }
  /// Does all steps. One of them may add others.
  void run() {
    for (last_step step = take(); step.run != nullptr; step = take()) {
      step.run(step.with);
    }
  }

private:
  last_step take() {
    lock_.lock();
    if (newest_->count == 0 && newest_->before != nullptr) {
      last_steps *const empty = newest_;
      newest_ = empty->before;
      system::give_pages_back(empty, sizeof(last_steps));
    }
    last_step step = {};
    if (newest_->count != 0) {
      step = newest_->list[--newest_->count];
    }
    lock_.unlock();
    return step;
  }
  last_steps first_ = {};
  last_steps *newest_ = &first_;
  busy_lock lock_;
};
inline ending at_the_end;

} // namespace detail::start
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
