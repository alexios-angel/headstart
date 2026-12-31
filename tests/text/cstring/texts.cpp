#include "check.hpp"

#include <headstart/cstring.hpp>
#include <headstart/detail/errc.hpp>

namespace hs = headstart;

CONSTEXPR_TEST(cstring, measures_and_compares) {
  CHECK(hs::strlen("") == 0 && hs::strlen("abc") == 3);
  CHECK(hs::strcmp("abc", "abc") == 0 && hs::strcmp("abc", "abd") < 0);
  CHECK(hs::strcmp("abc", "ab") > 0 && hs::strcmp("", "a") < 0);
  CHECK(hs::strcmp("\xff", "a") > 0); // as a character without a sign
  CHECK(hs::strncmp("abc", "abd", 2) == 0 && hs::strncmp("abc", "abd", 3) < 0);
  CHECK(hs::strncmp("ab", "ab", 9) == 0 && hs::strncmp("a", "b", 0) == 0);
  CHECK(hs::strcoll("a", "b") < 0);
}

CONSTEXPR_TEST(cstring, searches) {
  const char *text = "a cat, a hat";
  CHECK(hs::strchr(text, 'a') == text && hs::strrchr(text, 'a') == text + 10);
  CHECK(hs::strchr(text, 'x') == nullptr && hs::strrchr(text, 'x') == nullptr);
  CHECK(hs::strchr(text, '\0') == text + 12 &&
        hs::strrchr(text, 0) == text + 12);
  CHECK(hs::strstr(text, "hat") == text + 9 && hs::strstr(text, "") == text);
  CHECK(hs::strstr(text, "hats") == nullptr && hs::strstr("", "a") == nullptr);
  CHECK(hs::strstr("aaab", "aab") != nullptr);
  CHECK(hs::strspn(text, "a ct") == 5 && hs::strspn(text, "x") == 0);
  CHECK(hs::strspn("aaa", "a") == 3 && hs::strcspn("abc", "") == 3);
  CHECK(hs::strcspn(text, ",") == 5 && hs::strcspn(text, "x") == 12);
  CHECK(hs::strpbrk(text, ",h") == text + 5 &&
        hs::strpbrk(text, "x") == nullptr);
  char own[] = "abc";
  *hs::strchr(own, 'b') = 'B';
  *hs::strrchr(own, 'c') = 'C';
  *hs::strpbrk(own, "a") = 'A';
  CHECK(hs::strcmp(own, "ABC") == 0 && hs::strstr(own, "BC") == own + 1);
}

CONSTEXPR_TEST(cstring, copies_texts) {
  char text[10] = "xxxxxxxxx";
  CHECK(hs::strcpy(text, "ab") == text && hs::strcmp(text, "ab") == 0);
  CHECK_EQ(text[3], 'x');
  CHECK(hs::strcat(text, "cd") == text && hs::strcmp(text, "abcd") == 0);
  CHECK(hs::strncat(text, "efgh", 2) == text &&
        hs::strcmp(text, "abcdef") == 0);
  hs::strncat(text, "g", 5);
  CHECK(hs::strcmp(text, "abcdefg") == 0);
  hs::strncpy(text, "123", 5);
  CHECK(hs::strcmp(text, "123") == 0 && text[4] == '\0' && text[5] == 'f');
  hs::strncpy(text, "4567", 2);
  CHECK(hs::strcmp(text, "453") == 0);
  CHECK(hs::strxfrm(text, "abcdef", 4) == 6 && hs::strcmp(text, "abc") == 0);
  CHECK(hs::strxfrm(nullptr, "abcdef", 0) == 6);
}

CONSTEXPR_TEST(cstring, cuts_words) {
  char text[] = ", one,, two ,";
  char *next = nullptr;
  CHECK(hs::strcmp(hs::strtok(text, ", ", next), "one") == 0);
  CHECK(hs::strcmp(hs::strtok(nullptr, ", ", next), "two") == 0);
  CHECK(hs::strtok(nullptr, ", ", next) == nullptr);
  CHECK(hs::strtok(nullptr, ", ", next) == nullptr);
  char last[] = "end";
  CHECK(hs::strcmp(hs::strtok(last, " ", next), "end") == 0);
  CHECK(hs::strtok(nullptr, " ", next) == nullptr);
}
// It remembers where it is in a variable that outlives every constant.
TEST(cstring, cuts_words_and_remembers_the_place) {
  static char text[] = "a-b"; // GCC warns if a shorter-lived one is remembered.
  CHECK(hs::strcmp(hs::strtok(text, "-"), "a") == 0);
  CHECK(hs::strcmp(hs::strtok(nullptr, "-"), "b") == 0);
  CHECK(hs::strtok(nullptr, "-") == nullptr);
}

/// What each error means, by its name.
struct meaning {
  hs::errc code;
  const char *text;
};
constexpr meaning meanings[] = {
    {hs::errc::address_family_not_supported, "Address family not supported"},
    {hs::errc::address_in_use, "Address in use"},
    {hs::errc::address_not_available, "Address not available"},
    {hs::errc::already_connected, "Already connected"},
    {hs::errc::argument_list_too_long, "Argument list too long"},
    {hs::errc::argument_out_of_domain,
     "Argument outside of the domain of the function"},
    {hs::errc::bad_address, "Bad address"},
    {hs::errc::bad_file_descriptor, "Bad file descriptor"},
    {hs::errc::bad_message, "Bad message"},
    {hs::errc::broken_pipe, "Broken pipe"},
    {hs::errc::connection_aborted, "Connection aborted"},
    {hs::errc::connection_already_in_progress,
     "Connection already in progress"},
    {hs::errc::connection_refused, "Connection refused"},
    {hs::errc::connection_reset, "Connection reset"},
    {hs::errc::cross_device_link, "Cross device link"},
    {hs::errc::destination_address_required, "Destination address required"},
    {hs::errc::device_or_resource_busy, "Device or resource busy"},
    {hs::errc::directory_not_empty, "Directory not empty"},
    {hs::errc::executable_format_error, "Executable format error"},
    {hs::errc::file_exists, "File exists"},
    {hs::errc::file_too_large, "File too large"},
    {hs::errc::filename_too_long, "File name too long"},
    {hs::errc::function_not_supported, "Function not supported"},
    {hs::errc::host_unreachable, "Host unreachable"},
    {hs::errc::identifier_removed, "Identifier removed"},
    {hs::errc::illegal_byte_sequence, "Illegal byte sequence"},
    {hs::errc::inappropriate_io_control_operation,
     "Inappropriate io control operation"},
    {hs::errc::interrupted, "Interrupted by a signal"},
    {hs::errc::invalid_argument, "Invalid argument"},
    {hs::errc::invalid_seek, "A place that can't be sought"},
    {hs::errc::io_error, "Input or output error"},
    {hs::errc::is_a_directory, "Is a directory"},
    {hs::errc::message_size, "Message too long"},
    {hs::errc::network_down, "Network down"},
    {hs::errc::network_reset, "Network reset"},
    {hs::errc::network_unreachable, "Network unreachable"},
    {hs::errc::no_buffer_space, "No buffer space"},
    {hs::errc::no_child_process, "No child process"},
    {hs::errc::no_link, "The link has been cut"},
    {hs::errc::no_lock_available, "No lock available"},
    {hs::errc::no_message, "No message"},
    {hs::errc::no_message_available, "No message available"},
    {hs::errc::no_protocol_option, "No protocol option"},
    {hs::errc::no_space_on_device, "No space on device"},
    {hs::errc::no_stream_resources, "No stream resources"},
    {hs::errc::no_such_device, "No such device"},
    {hs::errc::no_such_device_or_address, "No such device or address"},
    {hs::errc::no_such_file_or_directory, "No such file or directory"},
    {hs::errc::no_such_process, "No such process"},
    {hs::errc::not_a_directory, "Not a directory"},
    {hs::errc::not_a_socket, "Not a socket"},
    {hs::errc::not_a_stream, "Not a stream"},
    {hs::errc::not_connected, "Not connected"},
    {hs::errc::not_enough_memory, "Not enough memory"},
    {hs::errc::not_supported, "Not supported"},
    {hs::errc::operation_canceled, "Operation canceled"},
    {hs::errc::operation_in_progress, "Operation in progress"},
    {hs::errc::operation_not_permitted, "Operation not permitted"},
    {hs::errc::operation_not_supported, "Operation not supported"},
    {hs::errc::operation_would_block, "Operation would block"},
    {hs::errc::owner_dead, "Owner dead"},
    {hs::errc::permission_denied, "Permission denied"},
    {hs::errc::protocol_error, "Protocol error"},
    {hs::errc::protocol_not_supported, "Protocol not supported"},
    {hs::errc::read_only_file_system, "Read only file system"},
    {hs::errc::resource_deadlock_would_occur, "Resource deadlock would occur"},
    {hs::errc::resource_unavailable_try_again,
     "Resource unavailable, try again"},
    {hs::errc::result_out_of_range, "Result out of range"},
    {hs::errc::state_not_recoverable, "State not recoverable"},
    {hs::errc::stream_timeout, "Stream timeout"},
    {hs::errc::text_file_busy, "Text file busy"},
    {hs::errc::timed_out, "Timed out"},
    {hs::errc::too_many_files_open, "Too many files open"},
    {hs::errc::too_many_files_open_in_system, "Too many files open in system"},
    {hs::errc::too_many_links, "Too many links"},
    {hs::errc::too_many_symbolic_link_levels, "Too many symbolic link levels"},
    {hs::errc::value_too_large, "Value too large"},
    {hs::errc::wrong_protocol_type, "Wrong protocol type"},
};
CONSTEXPR_TEST(cstring, explains_errors) {
  CHECK(hs::strcmp(hs::strerror(0), "No error") == 0);
  for (const meaning &each : meanings) {
    const auto code = static_cast<int>(each.code);
    // Two names of one error in Linux, whose texts all systems have.
    const bool is_shared =
        each.code == hs::errc::not_supported ||
        each.code == hs::errc::operation_not_supported ||
        each.code == hs::errc::operation_would_block ||
        each.code == hs::errc::resource_unavailable_try_again;
    CHECK(is_shared || hs::strcmp(hs::strerror(code), each.text) == 0);
  }
  CHECK(hs::strcmp(hs::strerror(2), "No such file or directory") == 0);
  CHECK(hs::strcmp(hs::strerror(-1), "Unknown error") == 0);
}
