#ifndef HEADSTART_DETAIL_TARGET_HPP
#define HEADSTART_DETAIL_TARGET_HPP

/// \file
/// The system. Each of these files is empty in a program for another one, so a
/// new one is a file with the same functions, and a line here.

#include "../system/linux.hpp"
#include "../system/macos.hpp"
#include "../system/windows.hpp"

// For all others, so it comes last.
#include "../system/unknown.hpp"

#endif
