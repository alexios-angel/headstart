#ifndef HEADSTART_ARCH_ARM64_ATOMICS_HPP
#define HEADSTART_ARCH_ARM64_ATOMICS_HPP

/// \file
/// Compilers for ARM call functions for atomic operations, which choose better
/// instructions on a processor of version 8.1. These are for a program without
/// libgcc, and take the ones of version 8.0, which every processor has.

#if defined(__aarch64__) && defined(__ELF__)
// `a` makes the load an acquire and `l` the store a release. `b` says how many
// bytes they take, and `w` which part of a register.
#define HEADSTART_CHANGE(name, bits, b, w, order, a, l, end, work)             \
  extern "C" __attribute__((__used__)) inline bits __aarch64_##name##_##order( \
      bits with, bits *place) noexcept {                                       \
    bits old, now;                                                             \
    unsigned failed;                                                           \
    __asm__ volatile("0: ld" a "xr" b " %" w "0, %3\n " work "\n st" l "xr" b  \
                     " %w2, %" w "1, %3\n cbnz %w2, 0b" end                    \
                     : "=&r"(old), "=&r"(now), "=&r"(failed), "+Q"(*place)     \
                     : "r"(with)                                               \
                     : "memory");                                              \
    return old;                                                                \
  }
#define HEADSTART_COMPARE(name, bits, b, w, order, a, l, end, extend)          \
  extern "C" __attribute__((__used__)) inline bits __aarch64_##name##_##order( \
      bits old, bits now, bits *place) noexcept {                              \
    bits found;                                                                \
    unsigned failed;                                                           \
    __asm__ volatile("0: ld" a "xr" b " %" w "0, %2\n cmp %" w "0, %" w        \
                     "3" extend "\n b.ne 1f\n st" l "xr" b " %w1, %" w         \
                     "4, %2\n cbnz %w1, 0b\n1:" end                            \
                     : "=&r"(found), "=&r"(failed), "+Q"(*place)               \
                     : "r"(old), "r"(now)                                      \
                     : "cc", "memory");                                        \
    return found;                                                              \
  }
#define HEADSTART_ORDERS(make, name, bits, b, w, work)                         \
  make(name, bits, b, w, relax, "", "", "", work)                              \
      make(name, bits, b, w, acq, "a", "", "", work)                           \
          make(name, bits, b, w, rel, "", "l", "", work)                       \
              make(name, bits, b, w, acq_rel, "a", "l", "", work)              \
                  make(name, bits, b, w, sync, "", "l", "\n dmb ish", work)
#define HEADSTART_SIZES(name, work)                                            \
  HEADSTART_ORDERS(HEADSTART_CHANGE, name##1, unsigned char, "b", "w", work)   \
  HEADSTART_ORDERS(HEADSTART_CHANGE, name##2, unsigned short, "h", "w", work)  \
  HEADSTART_ORDERS(HEADSTART_CHANGE, name##4, unsigned, "", "w", work)         \
  HEADSTART_ORDERS(HEADSTART_CHANGE, name##8, unsigned long, "", "x", work)
HEADSTART_SIZES(swp, "mov %x1, %x4")
HEADSTART_SIZES(ldadd, "add %x1, %x0, %x4")
HEADSTART_SIZES(ldclr, "bic %x1, %x0, %x4")
HEADSTART_SIZES(ldeor, "eor %x1, %x0, %x4")
HEADSTART_SIZES(ldset, "orr %x1, %x0, %x4")
HEADSTART_ORDERS(HEADSTART_COMPARE, cas1, unsigned char, "b", "w", ", uxtb")
HEADSTART_ORDERS(HEADSTART_COMPARE, cas2, unsigned short, "h", "w", ", uxth")
HEADSTART_ORDERS(HEADSTART_COMPARE, cas4, unsigned, "", "w", "")
HEADSTART_ORDERS(HEADSTART_COMPARE, cas8, unsigned long, "", "x", "")
#endif

#endif
