#ifndef HEADSTART_DETAIL_PMR_HPP
#define HEADSTART_DETAIL_PMR_HPP

#include "byte.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The name of an allocator that memory_resource.hpp has. Each container has a
/// short name with it, such as pmr::vector, and a program that uses one of them
/// includes that header, too.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace pmr {
template <class T = byte> class polymorphic_allocator;
} // namespace pmr
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
