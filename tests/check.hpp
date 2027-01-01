#ifndef HEADSTART_TESTS_CHECK_HPP
#define HEADSTART_TESTS_CHECK_HPP

/// \file
/// The tests are written with GoogleTest. Most of them run twice: in a constant
/// while they compile, and again when the program runs, because Headstart may
/// go another way then.
///
///   CONSTEXPR_TEST(area, name) {}     runs twice
///   CONSTEXPR_20_TEST(area, name) {}  runs twice since C++20, for what needs
///                                     memory or destructors, and once before
///   TEST(area, name) {}               only runs, and a comment says why
///   CHECK(x)                          works in all three
///   CHECK_EQ(a, b)                    the same for a == b, and shows both
///
/// Matchers, mocks and tests for many types are those of GoogleTest. A file
/// that uses them says `// needs: googlemock`, because it is left out where
/// GoogleTest can't go.

#if HEADSTART_GOOGLETEST
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#endif

// Two versions of clang can't read all of the C++ library of GCC 14. A test
// that compares with it leaves out what the library itself can't do there.
#if defined(__clang__) && !defined(__apple_build_version__)
// From C++20 on, clang 16 finds two operators < for std::queue and std::stack.
#define HEADSTART_STD_COMPARES_QUEUES                                          \
  !(__clang_major__ == 16 && __cplusplus > 201703L)
// In C++23, clang 17 can't make a std::tuple of one reference, which operator[]
// of std's maps does, nor turn a range into a std::pair.
#define HEADSTART_STD_MAKES_TUPLES                                             \
  !(__clang_major__ == 17 && __cplusplus > 202002L)
#else
#define HEADSTART_STD_COMPARES_QUEUES 1
#define HEADSTART_STD_MAKES_TUPLES 1
#endif

namespace check {

#if HEADSTART_GOOGLETEST
inline void failed(const char *file, int line, const char *text) {
  ADD_FAILURE_AT(file, line) << "  " << text << " doesn't hold";
}
template <class A, class B>
void not_equal(const A &a, const B &b, const char *file, int line,
               const char *text) {
  ADD_FAILURE_AT(file, line)
      << "  " << text << " aren't equal:\n    " << testing::PrintToString(a)
      << "\n    " << testing::PrintToString(b);
}
#else
/// One of the tests of a program without GoogleTest. See main.cpp.
struct test {
  test(const char *as_name, void (*with_body)());

  const char *name;
  void (*body)();
  test *next;
};
void failed(const char *file, int line, const char *text);
template <class A, class B>
void not_equal(const A &, const B &, const char *file, int line,
               const char *text) {
  check::failed(file, line, text);
}
#define TEST(area, name)                                                       \
  static void area##_##name##_body();                                          \
  static const check::test area##_##name##_entry(#area "." #name,              \
                                                 area##_##name##_body);        \
  static void area##_##name##_body()
#endif

// `failed` and `not_equal` aren't constexpr. A constant that comes to one of
// them is an error, and the compiler shows the line and the values.
//
// `holds` has to be a function. With `x ? void() : failed()` the compiler works
// out an x that it knows, and nothing of it would ever run.
constexpr void holds(bool good, const char *file, int line, const char *text) {
  if (!good) {
    check::failed(file, line, text);
  }
}
template <class A, class B>
constexpr void equal(const A &a, const B &b, const char *file, int line,
                     const char *text) {
  if (!(a == b)) {
    check::not_equal(a, b, file, line, text);
  }
}

template <class Test> void twice() {
  static_assert((Test::body(), true));
  Test::body();
}

} // namespace check

#define CHECK(...)                                                             \
  check::holds(static_cast<bool>(__VA_ARGS__), __FILE__, __LINE__, #__VA_ARGS__)
#define CHECK_EQ(...)                                                          \
  check::equal(__VA_ARGS__, __FILE__, __LINE__, #__VA_ARGS__)

// Visual Studio warns of a type that is larger than its members. This says that
// it's meant, on the line in front of the closing brace.
#if defined(_MSC_VER) && !defined(__clang__)
#define PADDED __pragma(warning(suppress : 4324))
#else
#define PADDED
#endif

// The name ends in _twice, so --gtest_filter=*_twice runs all of this kind.
#define CONSTEXPR_TEST(area, name)                                             \
  struct area##_##name##_constant {                                            \
    static constexpr void body();                                              \
  };                                                                           \
  TEST(area, name##_twice) { check::twice<area##_##name##_constant>(); }       \
  constexpr void area##_##name##_constant::body()

// GCC 10 calls its C++20 201709L. It can't make arrays in a constant, see
// docs/not-constexpr.md, so there these tests only run.
#if __cplusplus >= 202002L || (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L)
#define CONSTEXPR_20_TEST(area, name) CONSTEXPR_TEST(area, name)
#else
#define CONSTEXPR_20_TEST(area, name) TEST(area, name)
#endif

#endif
