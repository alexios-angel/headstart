#ifndef HEADSTART_ARCH_I386_START_HPP
#define HEADSTART_ARCH_I386_START_HPP

/// \file
/// One thing that GCC for x86 with 32 bits expects of a C library, besides what
/// it expects everywhere. This is for a program without such a library.

#if defined(__i386__) && defined(__ELF__)
// In code that may lie at any place GCC calls this one for a broken stack.
__asm__(".pushsection .text\n.globl __stack_chk_fail_local\n"
        ".hidden __stack_chk_fail_local\n"
        ".type __stack_chk_fail_local, @function\n"
        "__stack_chk_fail_local:\n jmp __stack_chk_fail\n.popsection\n");
#endif

#endif
