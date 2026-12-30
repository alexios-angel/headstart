#ifndef HEADSTART_DETAIL_CTC_STD_HPP
#define HEADSTART_DETAIL_CTC_STD_HPP

#include "construct.hpp"
#include "iterator_traits.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// All that compile-time-containers takes from std. A program that defines
/// CTC_STD_HEADER as the name of this file can use them without <cstddef> and
/// <numeric>. The headers above have initializer_list, the placement new and
/// the tags of iterators.

// All libraries define it like this, so a program may read <cstddef> as well.
namespace std {
enum class byte : unsigned char;
} // namespace std

#endif
