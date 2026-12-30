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
    "no error\0"
    "operation not permitted\0"
    "no such file or directory\0"
    "no such process\0"
    "interrupted by a signal\0"
    "input or output error\0"
    "no such device or address\0"
    "argument list too long\0"
    "executable format error\0"
    "bad file descriptor\0"
    "no child process\0"
    "operation would block\0"
    "not enough memory\0"
    "permission denied\0"
    "bad address\0\0"
    "device or resource busy\0"
    "file exists\0"
    "cross device link\0"
    "no such device\0"
    "not a directory\0"
    "is a directory\0"
    "invalid argument\0"
    "too many files open in system\0"
    "too many files open\0"
    "inappropriate io control operation\0"
    "text file busy\0"
    "file too large\0"
    "no space on device\0"
    "a place that can't be sought\0"
    "read only file system\0"
    "too many links\0"
    "broken pipe\0"
    "argument outside of the domain of the function\0"
    "result out of range\0"
    "resource deadlock would occur\0"
    "file name too long\0"
    "no lock available\0"
    "function not supported\0"
    "directory not empty\0"
    "too many symbolic link levels\0\0"
    "no message\0"
    "identifier removed\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0"
    "not a stream\0"
    "no message available\0"
    "stream timeout\0"
    "no stream resources\0\0\0\0"
    "the link has been cut\0\0\0\0"
    "protocol error\0\0\0"
    "bad message\0"
    "value too large\0\0\0\0\0\0\0\0\0"
    "illegal byte sequence\0\0\0\0"
    "not a socket\0"
    "destination address required\0"
    "message too long\0"
    "wrong protocol type\0"
    "no protocol option\0"
    "protocol not supported\0\0"
    "not supported\0\0"
    "address family not supported\0"
    "address in use\0"
    "address not available\0"
    "network down\0"
    "network unreachable\0"
    "network reset\0"
    "connection aborted\0"
    "connection reset\0"
    "no buffer space\0"
    "already connected\0"
    "not connected\0\0\0"
    "timed out\0"
    "connection refused\0\0"
    "host unreachable\0"
    "connection already in progress\0"
    "operation in progress\0\0\0\0\0\0\0\0\0\0"
    "operation canceled\0\0\0\0\0"
    "owner dead\0"
    "state not recoverable\0";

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

/// What the number of an error means. The text lives as long as the program.
template <int = 0>
[[nodiscard]] constexpr const char *error_text(int code) noexcept {
#if defined(_WIN32) || defined(__APPLE__)
  constexpr int known = sizeof(linux_errors) - 1;
  code = code >= 0 && code < known ? linux_errors[code] : -1;
#endif
  const char *at = error_texts;
  const char *const end = error_texts + sizeof(error_texts) - 1;
  for (; code > 0 && at != end; ++at) {
    code -= *at == '\0' ? 1 : 0;
  }
  return code == 0 && at != end && *at != '\0' ? at : "unknown error";
}

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
