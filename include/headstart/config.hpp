#ifndef HEADSTART_CONFIG_HPP
#define HEADSTART_CONFIG_HPP

/// \file
/// Every macro that a user may set, and below them what the library has to know
/// about the compiler. Set them for the whole program, for example with
/// `-DHEADSTART_CHECKS=1`: files that disagree on the first two don't link.

/// 1: a broken precondition, such as an index behind the end, calls the failure
/// handler. 0, the default: only constants are checked.
#ifndef HEADSTART_CHECKS
#define HEADSTART_CHECKS 0
#endif

/// 1: errors are thrown. 0: they call the failure handler. The default is what
/// the compiler was told, as with `-fno-exceptions`.
#ifndef HEADSTART_EXCEPTIONS
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(_CPPUNWIND)
#define HEADSTART_EXCEPTIONS 1
#else
#define HEADSTART_EXCEPTIONS 0
#endif
#endif

/// What the failure handler does. It must not return.
#ifndef HEADSTART_ABORT
#if defined(_MSC_VER) && !defined(__clang__)
extern "C" __declspec(noreturn) void __fastfail(unsigned);
#define HEADSTART_ABORT(text) __fastfail(7) // as abort() does
#else
#define HEADSTART_ABORT(text) __builtin_trap()
#endif
#endif

/// 0: no vector instructions, only loops. The default is 1, and then the flags
/// of the compiler, such as `-mavx2`, choose which ones.
#ifndef HEADSTART_SIMD
#define HEADSTART_SIMD 1
#endif

/// 1: warnings about code inside of Headstart are shown. The default is 0, as
/// for every library that comes with a compiler.
#ifndef HEADSTART_WARNINGS
#define HEADSTART_WARNINGS 0
#endif

// The rest is not for users.

#ifdef __has_builtin
#define HEADSTART_HAS_BUILTIN(name) __has_builtin(name)
#else
#define HEADSTART_HAS_BUILTIN(name) 0
#endif

// GCC 15 and clang 19 have a builtin for every kind of type. An older clang
// gives some of their names up when libstdc++ uses these for something else.
#if HEADSTART_HAS_BUILTIN(__is_unbounded_array) &&                             \
    HEADSTART_HAS_BUILTIN(__is_layout_compatible)
#define HEADSTART_KIND_BUILTINS 1
#else
#define HEADSTART_KIND_BUILTINS 0
#endif

#if defined(_MSC_VER) && !defined(__clang__)
#define HEADSTART_MSVC _MSC_VER
#define HEADSTART_GCC 0
#elif defined(__clang__)
#define HEADSTART_MSVC 0
#define HEADSTART_GCC 0
#else
#define HEADSTART_MSVC 0
#define HEADSTART_GCC __GNUC__
#endif

// GCC and clang have types for numbers that are side by side in one register.
// An x86 of 32 bits has such registers only if a flag says so.
#if HEADSTART_SIMD && !HEADSTART_MSVC &&                                       \
    (!defined(__i386__) || defined(__SSE2__))
#define HEADSTART_ROWS 1
#else
#define HEADSTART_ROWS 0
#endif

#if defined(_MSVC_LANG)
#define HEADSTART_STANDARD _MSVC_LANG
#else
#define HEADSTART_STANDARD __cplusplus
#endif

// Each header asks for it behind its includes. GCC 10 and 11 have no other way
// to stay silent about `explicit(condition)` in C++17.
#if HEADSTART_MSVC || (HEADSTART_WARNINGS && !(HEADSTART_GCC && __GNUC__ < 12))
#define HEADSTART_SYSTEM_HEADER 0
#else
#define HEADSTART_SYSTEM_HEADER 1
#endif

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define HEADSTART_BIG_ENDIAN 1
#else
#define HEADSTART_BIG_ENDIAN 0
#endif

#if defined(__cpp_concepts) && __cpp_concepts >= 201907L
#define HEADSTART_CONCEPTS 1
#else
#define HEADSTART_CONCEPTS 0
#endif

// clang 11 and that of Xcode 12, which calls itself 12, have faults of their
// own in constants.
#if defined(__clang__) &&                                                      \
    (__clang_major__ < 12 ||                                                   \
     (defined(__apple_build_version__) && __clang_major__ < 13))
#define HEADSTART_CLANG_11 1
#else
#define HEADSTART_CLANG_11 0
#endif

// A text can be an argument of a template.
#if HEADSTART_CONCEPTS && ((defined(__cpp_nontype_template_args) &&            \
                            __cpp_nontype_template_args >= 201911L) ||         \
                           (defined(__clang__) && __clang_major__ >= 18))
#define HEADSTART_TEXT_PARAMETERS 1
#else
#define HEADSTART_TEXT_PARAMETERS 0
#endif

#if defined(__cpp_impl_three_way_comparison) &&                                \
    __cpp_impl_three_way_comparison >= 201907L
#define HEADSTART_SPACESHIP 1
#else
#define HEADSTART_SPACESHIP 0
#endif

// What needs destructors, memory or a change of a union's member in a constant
// is constexpr since C++20.
#if defined(__cpp_constexpr_dynamic_alloc) &&                                  \
    __cpp_constexpr_dynamic_alloc >= 201907L
#define HEADSTART_CONSTEXPR20 constexpr
#define HEADSTART_CONSTANT_MEMORY 1
/// Whether a function with HEADSTART_CONSTEXPR20 runs in a constant now.
#define HEADSTART_IN_CONSTANT20 __builtin_is_constant_evaluated()
#else
#define HEADSTART_CONSTEXPR20 inline
#define HEADSTART_CONSTANT_MEMORY 0
#define HEADSTART_IN_CONSTANT20 false
#endif

// For a function that only runs while compiling. Where there is no such thing
// it runs then if it is in a constant.
#ifdef __cpp_consteval
#define HEADSTART_CONSTEVAL consteval
#else
#define HEADSTART_CONSTEVAL constexpr
#endif

// Since C++26 a constant can throw and catch.
#if defined(__cpp_constexpr_exceptions) && HEADSTART_EXCEPTIONS
#define HEADSTART_CONSTEXPR_THROW constexpr
#else
#define HEADSTART_CONSTEXPR_THROW
#endif

/// Between these two GCC doesn't warn of writes behind the end of an object. It
/// warns of what happens on paths that no program takes, also in the headers of
/// a system, as soon as they become a part of a user's function.
#if HEADSTART_GCC >= 11
#define HEADSTART_TRUSTED_WRITES_BEGIN                                         \
  _Pragma("GCC diagnostic push")                                               \
      _Pragma("GCC diagnostic ignored \"-Warray-bounds\"")                     \
          _Pragma("GCC diagnostic ignored \"-Wrestrict\"")                     \
              _Pragma("GCC diagnostic ignored \"-Wstringop-overflow\"")        \
                  _Pragma("GCC diagnostic ignored \"-Wstringop-overread\"")
#define HEADSTART_TRUSTED_WRITES_END _Pragma("GCC diagnostic pop")
#else
#define HEADSTART_TRUSTED_WRITES_BEGIN
#define HEADSTART_TRUSTED_WRITES_END
#endif

/// HEADSTART_COLD is for what hardly ever happens, such as throwing. GCC builds
/// it for size, and with it everything that always leads there. So never put it
/// on a function that a constructor always calls, or the whole constructor gets
/// slow. HEADSTART_NEVER_INLINE only keeps a function out of line.
/// HEADSTART_RARELY is for a condition that hardly ever holds.
#if HEADSTART_MSVC
#define HEADSTART_COLD __declspec(noinline)
#define HEADSTART_NEVER_INLINE __declspec(noinline)
#define HEADSTART_ALWAYS_INLINE __forceinline
#define HEADSTART_RARELY(...) (__VA_ARGS__)
// Visual Studio 2019 knows the attribute in C++17 as well, but warns of it.
#define HEADSTART_NO_UNIQUE_ADDRESS                                            \
  __pragma(warning(suppress : 4848)) [[msvc::no_unique_address]]
#define HEADSTART_TAG(name)
// Visual Studio 2019 can't even read the question, because it has a keyword in
// it. So this is no single condition with &&.
#if HEADSTART_MSVC >= 1930
#if __has_cpp_attribute(msvc::constexpr)
#define HEADSTART_MSVC_CONSTEXPR [[msvc::constexpr]]
#endif
#endif
#ifndef HEADSTART_MSVC_CONSTEXPR
#define HEADSTART_MSVC_CONSTEXPR
#endif
#else
#define HEADSTART_COLD __attribute__((__cold__, __noinline__))
#define HEADSTART_NEVER_INLINE __attribute__((__noinline__))
#define HEADSTART_ALWAYS_INLINE __attribute__((__always_inline__)) inline
#define HEADSTART_RARELY(...) __builtin_expect((__VA_ARGS__), 0)
#if defined(_MSC_VER)
#define HEADSTART_NO_UNIQUE_ADDRESS [[msvc::no_unique_address]]
#else
#define HEADSTART_NO_UNIQUE_ADDRESS [[no_unique_address]]
#endif
/// For a function whose code depends on a flag such as `-mavx2`: files with
/// other flags have one of their own.
#define HEADSTART_TAG(name) __attribute__((__abi_tag__(name)))
#define HEADSTART_MSVC_CONSTEXPR
#endif

/// For what a program may have only once, such as an exception that one part
/// throws and another one catches, or a variable whose address says something.
/// Without it each shared library that hides its names has one of its own. On
/// Windows each DLL has one all the same.
#if defined(_WIN32)
#define HEADSTART_ONE_PER_PROGRAM
#else
#define HEADSTART_ONE_PER_PROGRAM __attribute__((__visibility__("default")))
#endif

// `explicit(condition)` is of C++20, but every compiler has it in C++17, too.
// Between these two lines a header may use it without a warning.
#if HEADSTART_MSVC
#define HEADSTART_EXTENSIONS_ON                                                \
  __pragma(warning(push)) __pragma(warning(disable : 5053))
#define HEADSTART_EXTENSIONS_OFF __pragma(warning(pop))
#elif defined(__clang__)
#define HEADSTART_EXTENSIONS_ON                                                \
  _Pragma("clang diagnostic push")                                             \
      _Pragma("clang diagnostic ignored \"-Wc++2a-extensions\"")
#define HEADSTART_EXTENSIONS_OFF _Pragma("clang diagnostic pop")
#elif HEADSTART_GCC >= 12
#define HEADSTART_EXTENSIONS_ON                                                \
  _Pragma("GCC diagnostic push")                                               \
      _Pragma("GCC diagnostic ignored \"-Wc++20-extensions\"")
#define HEADSTART_EXTENSIONS_OFF _Pragma("GCC diagnostic pop")
#else
#define HEADSTART_EXTENSIONS_ON
#define HEADSTART_EXTENSIONS_OFF
#endif

// Only a standard library may define "text"sv and others without an underscore.
// Between these two lines a header does, without a warning.
#if HEADSTART_MSVC
#define HEADSTART_LITERALS_ON                                                  \
  __pragma(warning(push)) __pragma(warning(disable : 4455))
#define HEADSTART_LITERALS_OFF __pragma(warning(pop))
#elif defined(__clang__)
#define HEADSTART_LITERALS_ON                                                  \
  _Pragma("clang diagnostic push")                                             \
      _Pragma("clang diagnostic ignored \"-Wuser-defined-literals\"")
#define HEADSTART_LITERALS_OFF _Pragma("clang diagnostic pop")
#else
#define HEADSTART_LITERALS_ON                                                  \
  _Pragma("GCC diagnostic push")                                               \
      _Pragma("GCC diagnostic ignored \"-Wliteral-suffix\"")
#define HEADSTART_LITERALS_OFF _Pragma("GCC diagnostic pop")
#endif

// Several empty base classes take no room, but MSVC has to be told so.
#if defined(_MSC_VER)
#define HEADSTART_EMPTY_BASES __declspec(empty_bases)
#else
#define HEADSTART_EMPTY_BASES
#endif

// How std is opened, to declare a name in it that the compiler looks for.
// libc++ has another namespace inside, whose name is in its smallest file.
#if __has_include(<__config_site>)
#include <__config_site>
#ifdef _LIBCPP_ABI_NAMESPACE
#define HEADSTART_BEGIN_STD                                                    \
  namespace std {                                                              \
  inline namespace _LIBCPP_ABI_NAMESPACE {
#else
#define HEADSTART_BEGIN_STD                                                    \
  namespace std {                                                              \
  inline namespace __1 {
#endif
#define HEADSTART_END_STD                                                      \
  }                                                                            \
  }
#else
#define HEADSTART_BEGIN_STD namespace std {
#define HEADSTART_END_STD }
#endif

// The namespace says on which options a file was compiled.
#if HEADSTART_CHECKS && HEADSTART_EXCEPTIONS
#define HEADSTART_ABI v1_checked
#elif HEADSTART_CHECKS
#define HEADSTART_ABI v1_checked_quiet
#elif HEADSTART_EXCEPTIONS
#define HEADSTART_ABI v1
#else
#define HEADSTART_ABI v1_quiet
#endif

#endif
