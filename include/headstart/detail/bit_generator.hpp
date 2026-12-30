#ifndef HEADSTART_DETAIL_BIT_GENERATOR_HPP
#define HEADSTART_DETAIL_BIT_GENERATOR_HPP

#include "../concepts.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What an algorithm wants of a source of random numbers.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {

/// A function that gives whole numbers from min() to max(), each as likely as
/// the others.
template <class G>
concept uniform_random_bit_generator =
    invocable<G &> && unsigned_integral<invoke_result_t<G &>> && requires {
      { (G::min)() } -> same_as<invoke_result_t<G &>>;
      { (G::max)() } -> same_as<invoke_result_t<G &>>;
      requires bool_constant<((G::min)() < (G::max)())>::value;
    };

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
