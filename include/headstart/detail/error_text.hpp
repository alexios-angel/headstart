#ifndef HEADSTART_DETAIL_ERROR_TEXT_HPP
#define HEADSTART_DETAIL_ERROR_TEXT_HPP

#include "../config.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What the errors of a system mean, in English.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// All meanings in one text, in the order of Linux's numbers, each one with a 0
/// at its end. A compiler needs five times as long to read a table of texts.
inline constexpr char error_texts[] =
    "No error\0"
    "Operation not permitted\0"
    "No such file or directory\0"
    "No such process\0"
    "Interrupted by a signal\0"
    "Input or output error\0"
    "No such device or address\0"
    "Argument list too long\0"
    "Executable format error\0"
    "Bad file descriptor\0"
    "No child process\0"
    "Operation would block\0"
    "Not enough memory\0"
    "Permission denied\0"
    "Bad address\0\0"
    "Device or resource busy\0"
    "File exists\0"
    "Cross device link\0"
    "No such device\0"
    "Not a directory\0"
    "Is a directory\0"
    "Invalid argument\0"
    "Too many files open in system\0"
    "Too many files open\0"
    "Inappropriate io control operation\0"
    "Text file busy\0"
    "File too large\0"
    "No space on device\0"
    "A place that can't be sought\0"
    "Read only file system\0"
    "Too many links\0"
    "Broken pipe\0"
    "Argument outside of the domain of the function\0"
    "Result out of range\0"
    "Resource deadlock would occur\0"
    "File name too long\0"
    "No lock available\0"
    "Function not supported\0"
    "Directory not empty\0"
    "Too many symbolic link levels\0\0"
    "No message\0"
    "Identifier removed\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0"
    "Not a stream\0"
    "No message available\0"
    "Stream timeout\0"
    "No stream resources\0\0\0\0"
    "The link has been cut\0\0\0\0"
    "Protocol error\0\0\0"
    "Bad message\0"
    "Value too large\0\0\0\0\0\0\0\0\0"
    "Illegal byte sequence\0\0\0\0"
    "Not a socket\0"
    "Destination address required\0"
    "Message too long\0"
    "Wrong protocol type\0"
    "No protocol option\0"
    "Protocol not supported\0\0"
    "Not supported\0\0"
    "Address family not supported\0"
    "Address in use\0"
    "Address not available\0"
    "Network down\0"
    "Network unreachable\0"
    "Network reset\0"
    "Connection aborted\0"
    "Connection reset\0"
    "No buffer space\0"
    "Already connected\0"
    "Not connected\0\0\0"
    "Timed out\0"
    "Connection refused\0\0"
    "Host unreachable\0"
    "Connection already in progress\0"
    "Operation in progress\0\0\0\0\0\0\0\0\0\0"
    "Operation canceled\0\0\0\0\0"
    "Owner dead\0"
    "State not recoverable\0";

#if defined(_WIN32) || defined(__APPLE__)
/// The number that Linux has for each error of this system. A test compares all
/// meanings with the names in errc.hpp.
inline constexpr unsigned char linux_errors[] =
#ifdef _WIN32
    "\0\1\2\3\4\5\6\7\10\11\12\13\14\15\16\377\20\21\22\23\24\25\26\27\30"
    "\31\377\33\34\35\36\37\40\41\42\377\43\377\44\45\46\47\124\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377"
    "\377\377\377\377\142\143\141\162\112\175\147\157\150\131\161\53\163"
    "\152\50\132\144\146\145\151\75\103\52\134\77\74\153\203\130\137\137"
    "\377\113\202\107\135\133\76\156\32\13";
#else
    "\0\1\2\3\4\5\6\7\10\11\12\43\14\15\16\377\20\21\22\23\24\25\26\27\30"
    "\31\32\33\34\35\36\37\40\41\42\13\163\162\130\131\132\133\134\135"
    "\377\137\377\141\142\143\144\145\146\147\150\151\152\153\377\377\156"
    "\157\50\44\377\161\47\377\377\377\377\377\377\377\377\377\377\45\46"
    "\377\377\377\377\377\113\377\377\377\377\175\53\52\124\377\112\377"
    "\75\103\77\74\107\76\137\377\203\202";
#endif
#endif

/// What a number means that belongs to no error.
inline constexpr char unknown_error[] = "Unknown error";

/// What the number of an error means. The text lives as long as the program.
template <int = 0>
[[nodiscard]] constexpr const char *error_text(int code) noexcept {
#if defined(_WIN32) || defined(__APPLE__)
  constexpr int known = sizeof(linux_errors) - 1;
  // Visual Studio 2019 takes a byte above 127 for a negative number here.
  code = code >= 0 && code < known ? linux_errors[code] & 0xFF : -1;
#endif
  const char *at = error_texts;
  const char *const end = error_texts + sizeof(error_texts) - 1;
  for (; code > 0 && at != end; ++at) {
    code -= *at == '\0' ? 1 : 0;
  }
  return code == 0 && at != end && *at != '\0' ? at : unknown_error;
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
