#ifndef HEADSTART_TESTS_OUTPUT_HPP
#define HEADSTART_TESTS_OUTPUT_HPP

/// \file
/// For tests of what a program writes. Where a program can't read its own
/// output, CAN_READ_THE_OUTPUT isn't defined.

#include "check.hpp"

#include <cstdio>
#include <string>

/// An empty file that is gone as soon as somebody closes it.
inline std::FILE *temporary_file() {
#ifdef _MSC_VER // It warns of tmpfile().
  std::FILE *file = nullptr;
  tmpfile_s(&file);
#else
  std::FILE *const file = std::tmpfile();
#endif
  CHECK(file != nullptr);
  return file;
}
/// All that was written to a file. Closes it.
inline std::string text_of(std::FILE *file) {
  std::fseek(file, 0, SEEK_END);
  std::string text(static_cast<std::size_t>(std::ftell(file)), '\0');
  std::rewind(file);
  CHECK_EQ(std::fread(text.data(), 1, text.size(), file), text.size());
  std::fclose(file);
  return text;
}

#if __has_include(<unistd.h>)
#include <unistd.h>
#define CAN_READ_THE_OUTPUT 1

/// What a function writes to the standard output, or to the one for errors.
template <class F> std::string output_of(F act, std::FILE *stream = stdout) {
  std::fflush(stream);
  const int number = fileno(stream);
  const int before = dup(number);
  std::FILE *const file = temporary_file();
  dup2(fileno(file), number);
  act();
  std::fflush(stream);
  dup2(before, number);
  close(before);
  return text_of(file);
}
#endif

#endif
