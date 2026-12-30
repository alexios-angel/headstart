#ifndef HEADSTART_INPLACE_VECTOR_HPP
#define HEADSTART_INPLACE_VECTOR_HPP

#include "detail/ctc_std.hpp"
#ifndef CTC_STD_HEADER
#define CTC_STD_HEADER <initializer_list> // the rest is in the file above
#endif
#include "ctc/inplace_vector.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A vector that has room for a fixed number of elements inside itself. It is
/// the one of compile-time-containers, a library of its own. That one also has
/// strings, maps and queues of this kind, which can be template arguments.

namespace headstart {
inline namespace HEADSTART_ABI {
/// A row of up to N elements that never asks for memory.
///
///     hs::inplace_vector<int, 8> primes{2, 3, 5};
///     primes.push_back(7);
///
/// try_push_back() gives a null pointer if there is no room. push_back() ends
/// the program then, and in a constant it is an error.
using ctc::erase;
using ctc::erase_if;
using ctc::inplace_vector;
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
