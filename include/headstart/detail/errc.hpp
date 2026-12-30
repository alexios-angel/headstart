#ifndef HEADSTART_DETAIL_ERRC_HPP
#define HEADSTART_DETAIL_ERRC_HPP

#include "../config.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What can go wrong in a system, as in <system_error>, but without the rest of
/// that header: <charconv> needs three of these names.

// Each system has numbers of its own for them. A new one is a new column.
#if defined(_WIN32)
#define HEADSTART_ERROR(linux_number, apple_number, windows_number)            \
  windows_number
#elif defined(__APPLE__)
#define HEADSTART_ERROR(linux_number, apple_number, windows_number) apple_number
#else
#define HEADSTART_ERROR(linux_number, apple_number, windows_number) linux_number
#endif

namespace headstart {
inline namespace HEADSTART_ABI {

/// The errors of POSIX by their names. errc() means that all went well.
enum class errc {
  address_family_not_supported = HEADSTART_ERROR(97, 47, 102),
  address_in_use = HEADSTART_ERROR(98, 48, 100),
  address_not_available = HEADSTART_ERROR(99, 49, 101),
  already_connected = HEADSTART_ERROR(106, 56, 113),
  argument_list_too_long = HEADSTART_ERROR(7, 7, 7),
  argument_out_of_domain = HEADSTART_ERROR(33, 33, 33),
  bad_address = HEADSTART_ERROR(14, 14, 14),
  bad_file_descriptor = HEADSTART_ERROR(9, 9, 9),
  bad_message = HEADSTART_ERROR(74, 94, 104),
  broken_pipe = HEADSTART_ERROR(32, 32, 32),
  connection_aborted = HEADSTART_ERROR(103, 53, 106),
  connection_already_in_progress = HEADSTART_ERROR(114, 37, 103),
  connection_refused = HEADSTART_ERROR(111, 61, 107),
  connection_reset = HEADSTART_ERROR(104, 54, 108),
  cross_device_link = HEADSTART_ERROR(18, 18, 18),
  destination_address_required = HEADSTART_ERROR(89, 39, 109),
  device_or_resource_busy = HEADSTART_ERROR(16, 16, 16),
  directory_not_empty = HEADSTART_ERROR(39, 66, 41),
  executable_format_error = HEADSTART_ERROR(8, 8, 8),
  file_exists = HEADSTART_ERROR(17, 17, 17),
  file_too_large = HEADSTART_ERROR(27, 27, 27),
  filename_too_long = HEADSTART_ERROR(36, 63, 38),
  function_not_supported = HEADSTART_ERROR(38, 78, 40),
  host_unreachable = HEADSTART_ERROR(113, 65, 110),
  identifier_removed = HEADSTART_ERROR(43, 90, 111),
  illegal_byte_sequence = HEADSTART_ERROR(84, 92, 42),
  inappropriate_io_control_operation = HEADSTART_ERROR(25, 25, 25),
  interrupted = HEADSTART_ERROR(4, 4, 4),
  invalid_argument = HEADSTART_ERROR(22, 22, 22),
  invalid_seek = HEADSTART_ERROR(29, 29, 29),
  io_error = HEADSTART_ERROR(5, 5, 5),
  is_a_directory = HEADSTART_ERROR(21, 21, 21),
  message_size = HEADSTART_ERROR(90, 40, 115),
  network_down = HEADSTART_ERROR(100, 50, 116),
  network_reset = HEADSTART_ERROR(102, 52, 117),
  network_unreachable = HEADSTART_ERROR(101, 51, 118),
  no_buffer_space = HEADSTART_ERROR(105, 55, 119),
  no_child_process = HEADSTART_ERROR(10, 10, 10),
  no_link = HEADSTART_ERROR(67, 97, 121),
  no_lock_available = HEADSTART_ERROR(37, 77, 39),
  no_message = HEADSTART_ERROR(42, 91, 122),
  no_message_available = HEADSTART_ERROR(61, 96, 120),
  no_protocol_option = HEADSTART_ERROR(92, 42, 123),
  no_space_on_device = HEADSTART_ERROR(28, 28, 28),
  no_stream_resources = HEADSTART_ERROR(63, 98, 124),
  no_such_device = HEADSTART_ERROR(19, 19, 19),
  no_such_device_or_address = HEADSTART_ERROR(6, 6, 6),
  no_such_file_or_directory = HEADSTART_ERROR(2, 2, 2),
  no_such_process = HEADSTART_ERROR(3, 3, 3),
  not_a_directory = HEADSTART_ERROR(20, 20, 20),
  not_a_socket = HEADSTART_ERROR(88, 38, 128),
  not_a_stream = HEADSTART_ERROR(60, 99, 125),
  not_connected = HEADSTART_ERROR(107, 57, 126),
  not_enough_memory = HEADSTART_ERROR(12, 12, 12),
  not_supported = HEADSTART_ERROR(95, 45, 129),
  operation_canceled = HEADSTART_ERROR(125, 89, 105),
  operation_in_progress = HEADSTART_ERROR(115, 36, 112),
  operation_not_permitted = HEADSTART_ERROR(1, 1, 1),
  operation_not_supported = HEADSTART_ERROR(95, 102, 130),
  operation_would_block = HEADSTART_ERROR(11, 35, 140),
  owner_dead = HEADSTART_ERROR(130, 105, 133),
  permission_denied = HEADSTART_ERROR(13, 13, 13),
  protocol_error = HEADSTART_ERROR(71, 100, 134),
  protocol_not_supported = HEADSTART_ERROR(93, 43, 135),
  read_only_file_system = HEADSTART_ERROR(30, 30, 30),
  resource_deadlock_would_occur = HEADSTART_ERROR(35, 11, 36),
  resource_unavailable_try_again = HEADSTART_ERROR(11, 35, 11),
  result_out_of_range = HEADSTART_ERROR(34, 34, 34),
  state_not_recoverable = HEADSTART_ERROR(131, 104, 127),
  stream_timeout = HEADSTART_ERROR(62, 101, 137),
  text_file_busy = HEADSTART_ERROR(26, 26, 139),
  timed_out = HEADSTART_ERROR(110, 60, 138),
  too_many_files_open = HEADSTART_ERROR(24, 24, 24),
  too_many_files_open_in_system = HEADSTART_ERROR(23, 23, 23),
  too_many_links = HEADSTART_ERROR(31, 31, 31),
  too_many_symbolic_link_levels = HEADSTART_ERROR(40, 62, 114),
  value_too_large = HEADSTART_ERROR(75, 84, 132),
  wrong_protocol_type = HEADSTART_ERROR(91, 41, 136),
};

namespace detail {
/// That all went well. The standard writes errc(), because it has no name.
inline constexpr auto no_error = static_cast<errc>(0);
} // namespace detail

} // namespace HEADSTART_ABI
} // namespace headstart

#undef HEADSTART_ERROR

#endif
