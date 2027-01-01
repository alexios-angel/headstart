#include "output.hpp"

#include <headstart/print.hpp>
#include <headstart/string.hpp>
#include <headstart/thread.hpp>

#include <string>

#if defined(CAN_READ_THE_OUTPUT) && !defined(_WIN32)
#include <csignal>
#include <fcntl.h>
#include <pthread.h>

namespace hs = headstart;

/// A pipe, and a stream that writes into it. Without a buffer the library knows
/// at once what the system says, and keeps nothing for later.
class test_pipe {
public:
  explicit test_pipe(int buffering = _IONBF) {
    int ends[2] = {};
    CHECK_EQ(pipe(ends), 0);
    from = ends[0];
    to = fdopen(ends[1], "w");
    std::setvbuf(to, nullptr, buffering, 4096);
  }
  test_pipe(const test_pipe &) = delete;
  test_pipe &operator=(const test_pipe &) = delete;
  ~test_pipe() {
    stop_writing();
    close(from);
  }
  void stop_writing() {
    if (to != nullptr) {
      std::fclose(to);
      to = nullptr;
    }
  }
  /// Reads so many bytes, or what there is if nobody writes any more.
  std::string read_all(std::size_t size) const {
    std::string text(size, '\0');
    std::size_t done = 0;
    while (done != size) {
      const auto part = read(from, &text[done], size - done);
      if (part <= 0) {
        break;
      }
      done += static_cast<std::size_t>(part);
    }
    text.resize(done);
    return text;
  }

  int from = -1;
  std::FILE *to = nullptr;
};

/// The error that print() throws.
template <class F> static hs::errc error_of(F act) {
  try {
    act();
  } catch (const hs::system_error &error) {
    return static_cast<hs::errc>(error.code().value());
  }
  return hs::errc();
}

TEST(print, pipe_that_nobody_reads) {
  const auto before = std::signal(SIGPIPE, SIG_IGN);
  test_pipe out;
  close(out.from);
  out.from = -1;
  CHECK(error_of([&] { hs::print(out.to, "{}", 1); }) == hs::errc::broken_pipe);
  std::signal(SIGPIPE, before);
}

TEST(print, full_pipe_that_does_not_wait) {
  const test_pipe out;
  fcntl(fileno(out.to), F_SETFL, O_NONBLOCK);
  const std::string text(1000000, 'a');
  CHECK(error_of([&] { hs::print(out.to, "{}", text.c_str()); }) ==
        hs::errc::resource_unavailable_try_again);
}

// With a buffer the text waits there, and the library finds out later. So it is
// the one who empties the buffer that hears of it.
TEST(print, buffered_stream_whose_file_is_closed) {
  const test_pipe out(_IOFBF);
  close(fileno(out.to));
  CHECK(error_of([&] { hs::print(out.to, "{}", 1); }) == hs::errc());
  CHECK(std::fflush(out.to) != 0);
}

// A signal wakes a thread that waits for a reader. It is up to the C library
// what happens then, but no part of the text gets lost in silence.
TEST(print, signal_while_the_pipe_is_full) {
  struct sigaction wakes = {};
  struct sigaction before = {};
  wakes.sa_handler = [](int) {};
  sigaction(SIGUSR1, &wakes, &before);
  test_pipe out;
  const std::string text(1000000, 'a');
  std::string found;
  hs::thread reader([&, writer = pthread_self()] {
    for (int i = 0; i < 5; ++i) {
      usleep(10000);
      pthread_kill(writer, SIGUSR1);
    }
    found = out.read_all(text.size() + 1);
  });
  const hs::errc error =
      error_of([&] { hs::println(out.to, "{}", text.c_str()); });
  out.stop_writing();
  reader.join();
  sigaction(SIGUSR1, &before, nullptr);
  CHECK(error == hs::errc::interrupted || found == text + "\n");
}

TEST(print, output_that_is_closed) {
  std::fflush(stdout);
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  const int before = dup(STDOUT_FILENO);
  close(STDOUT_FILENO);
  const hs::errc error = error_of([] { hs::print("nobody can read this"); });
  dup2(before, STDOUT_FILENO);
  close(before);
  std::clearerr(stdout);
  CHECK(error == hs::errc::bad_file_descriptor);
  CHECK_EQ(output_of([] { hs::print("and {}", "this?"); }), "and this?");
}

/// How long a line is. A pipe takes less at a time.
constexpr std::size_t long_line = 100000;
static void print_lines(std::FILE *to, char letter) {
  const std::string text(long_line - 1, letter);
  for (int line = 0; line < 20; ++line) {
    hs::println(to, "{}", text.c_str());
  }
}
/// How many lines have the same letter in each place.
static int count_whole_lines(const std::string &text) {
  int whole = 0;
  for (std::size_t at = 0; at + long_line <= text.size(); at += long_line) {
    const std::string line = text.substr(at, long_line);
    whole += line == std::string(long_line - 1, line[0]) + "\n" ? 1 : 0;
  }
  return whole;
}

TEST(print, lines_of_many_threads) {
  const test_pipe out;
  hs::thread writers[4];
  for (int i = 0; i < 4; ++i) {
    writers[i] = hs::thread(print_lines, out.to, static_cast<char>('a' + i));
  }
  const std::string found = out.read_all(4 * 20 * long_line);
  for (hs::thread &writer : writers) {
    writer.join();
  }
  CHECK_EQ(found.size(), 4 * 20 * long_line);
  CHECK_EQ(count_whole_lines(found), 4 * 20);
}
#endif
