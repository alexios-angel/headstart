#include "check.hpp"

#include <headstart/detail/errc.hpp>

#include <system_error>

namespace hs = headstart;

// Every name of the standard has the number that the system gives it.
#define SAME(name)                                                             \
  CHECK_EQ(static_cast<int>(hs::errc::name), static_cast<int>(std::errc::name))

CONSTEXPR_TEST(errc, names_from_a_to_m) {
  SAME(address_family_not_supported);
  SAME(address_in_use);
  SAME(address_not_available);
  SAME(already_connected);
  SAME(argument_list_too_long);
  SAME(argument_out_of_domain);
  SAME(bad_address);
  SAME(bad_file_descriptor);
  SAME(bad_message);
  SAME(broken_pipe);
  SAME(connection_aborted);
  SAME(connection_already_in_progress);
  SAME(connection_refused);
  SAME(connection_reset);
  SAME(cross_device_link);
  SAME(destination_address_required);
  SAME(device_or_resource_busy);
  SAME(directory_not_empty);
  SAME(executable_format_error);
  SAME(file_exists);
  SAME(file_too_large);
  SAME(filename_too_long);
  SAME(function_not_supported);
  SAME(host_unreachable);
  SAME(identifier_removed);
  SAME(illegal_byte_sequence);
  SAME(inappropriate_io_control_operation);
  SAME(interrupted);
  SAME(invalid_argument);
  SAME(invalid_seek);
  SAME(io_error);
  SAME(is_a_directory);
  SAME(message_size);
}

CONSTEXPR_TEST(errc, names_from_n_to_z) {
  SAME(network_down);
  SAME(network_reset);
  SAME(network_unreachable);
  SAME(no_buffer_space);
  SAME(no_child_process);
  SAME(no_link);
  SAME(no_lock_available);
  SAME(no_message);
  SAME(no_protocol_option);
  SAME(no_space_on_device);
  SAME(no_such_device);
  SAME(no_such_device_or_address);
  SAME(no_such_file_or_directory);
  SAME(no_such_process);
  SAME(not_a_directory);
  SAME(not_a_socket);
  SAME(not_connected);
  SAME(not_enough_memory);
  SAME(not_supported);
  SAME(operation_canceled);
  SAME(operation_in_progress);
  SAME(operation_not_permitted);
  SAME(operation_not_supported);
  SAME(operation_would_block);
  SAME(owner_dead);
  SAME(permission_denied);
  SAME(protocol_error);
  SAME(protocol_not_supported);
  SAME(read_only_file_system);
  SAME(resource_deadlock_would_occur);
  SAME(resource_unavailable_try_again);
  SAME(result_out_of_range);
  SAME(state_not_recoverable);
  SAME(text_file_busy);
  SAME(timed_out);
  SAME(too_many_files_open);
  SAME(too_many_files_open_in_system);
  SAME(too_many_links);
  SAME(too_many_symbolic_link_levels);
  SAME(value_too_large);
  SAME(wrong_protocol_type);
}

CONSTEXPR_TEST(errc, no_error) {
  CHECK(hs::detail::no_error == hs::errc());
  CHECK_EQ(static_cast<int>(hs::errc()), 0);
}
