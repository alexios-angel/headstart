// Ours come first, because a program may read the headers of C after them.
#include <headstart/print.hpp>
#include <headstart/string.hpp>
#include <headstart/vector.hpp>

#include "output.hpp"

#include <cerrno>
#include <cstdio>
#include <string>

namespace hs = headstart;

TEST(print, file_of_the_c_library) {
  std::FILE *const file = temporary_file();
  const int number = 10;
  hs::print(file, "{} of {:.1f}", 3, 4.5);
  hs::println(file, "{}", '!');
  hs::println(file);
  hs::vprint_unicode(file, "{}|", hs::make_format_args(number));
  hs::vprint_nonunicode(file, "{:x}", hs::make_format_args(number));
  CHECK_EQ(text_of(file), "3 of 4.5!\n\n10|a");
}

namespace other {
/// A stream of somebody else. It takes so many bytes and no more.
struct stream {
  std::string text;
  std::size_t room = 1000000;
  int calls = 0;
};
/// The function that print() finds, because it stands beside the stream.
static std::size_t fwrite(const void *from, std::size_t size, std::size_t count,
                          stream *to) {
  const std::size_t left = (to->room - to->text.size()) / size;
  const std::size_t now = count < left ? count : left;
  to->text.append(static_cast<const char *>(from), size * now);
  ++to->calls;
  return now;
}
} // namespace other

// So the lines of two threads don't mix in a stream with a lock.
TEST(print, one_call_for_the_whole_text) {
  other::stream stream;
  hs::println(&stream, "{:x>5000} and {}", 1, "more");
  CHECK_EQ(stream.text, std::string(4999, 'x') + "1 and more\n");
  CHECK_EQ(stream.calls, 1);
}

// So nobody hears that a stream is closed who has nothing to write.
TEST(print, no_call_for_an_empty_text) {
  other::stream stream;
  hs::print(&stream, "");
  hs::print(&stream, "{}{}", "", hs::string());
  hs::vprint_unicode(&stream, "", hs::make_format_args());
  CHECK_EQ(stream.calls, 0);
  hs::println(&stream, "");
  CHECK_EQ(stream.text, "\n");
  CHECK_EQ(stream.calls, 1);
}

// Who gives no reason gets one.
TEST(print, stream_that_is_full) {
  other::stream stream;
  stream.room = 10;
  errno = 0;
  bool says_it = false;
  try {
    hs::print(&stream, "{}", "eleven bytes");
  } catch (const hs::system_error &error) {
    says_it = error.code() == hs::errc::io_error;
  }
  CHECK(says_it);
  CHECK_EQ(stream.calls, 1);
}

TEST(print, standard_output) {
  hs::print("{} and {}", "this", "");
  hs::println("{}", "that");
  hs::println();
}

#ifdef CAN_READ_THE_OUTPUT
TEST(print, text_with_values) {
  CHECK_EQ(output_of([] { hs::print("{} of {:.1f}", 3, 4.5); }), "3 of 4.5");
  CHECK_EQ(output_of([] { hs::println("{}!", "hello"); }), "hello!\n");
  CHECK_EQ(output_of([] { hs::println(); }), "\n");
  CHECK_EQ(output_of([] { hs::print(""); }), "");
  CHECK_EQ(output_of([] { hs::println("{}", hs::vector{1, 2}); }), "[1, 2]\n");
}

TEST(print, output_of_errors) {
  CHECK_EQ(output_of([] { hs::println(stderr, "{} is wrong", 1); }, stderr),
           "1 is wrong\n");
}

TEST(print, text_with_a_zero_in_it) {
  CHECK_EQ(output_of([] { hs::print("a{}b", '\0'); }), std::string("a\0b", 3));
}

TEST(print, long_text) {
  CHECK_EQ(output_of([] { hs::println("{:x>5000}", 1); }),
           std::string(4999, 'x') + "1\n");
}

TEST(print, order_with_the_c_library) {
  CHECK_EQ(output_of([] {
             std::printf("1 ");
             hs::print("{} ", 2);
             std::puts("3");
             hs::print(stdout, "{}\n", 4);
             hs::println("{}", 5);
             std::printf("6\n");
           }),
           "1 2 3\n4\n5\n6\n");
}

TEST(print, text_from_outside) {
  const int number = 10;
  CHECK_EQ(output_of([&] {
             hs::vprint_unicode("{}|", hs::make_format_args(number));
             hs::vprint_nonunicode("{:x}", hs::make_format_args(number));
           }),
           "10|a");
  CHECK_EQ(output_of([] { hs::println(hs::dynamic_format("{}"), 1); }), "1\n");
}

// clang calls both functions in such a line if a constant could.
TEST(print, only_the_text_that_is_chosen) {
  for (const bool good : {true, false}) {
    const std::string text =
        output_of([&] { good ? hs::print("yes") : hs::print("no"); });
    CHECK_EQ(text, good ? "yes" : "no");
  }
}
#endif
