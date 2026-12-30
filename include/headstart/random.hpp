#ifndef HEADSTART_RANDOM_HPP
#define HEADSTART_RANDOM_HPP

#include "detail/bit_generator.hpp"
#include "detail/counting_numbers.hpp"
#include "detail/engine_adaptors.hpp"
#include "detail/normal_numbers.hpp"
#include "detail/random_engines.hpp"
#include "detail/seed_seq.hpp"
#include "detail/uniform_numbers.hpp"
#include "detail/waiting_numbers.hpp"
#include "detail/weighted_numbers.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Random numbers, as in <random>, which work in a constant, too.
///
///     hs::mt19937 random(2026);
///     hs::uniform_int_distribution dice(1, 6);
///     const int number = dice(random);
///
/// Every engine gives exactly the numbers that the standard asks for. It leaves
/// open how a distribution makes others of them, so each std does it in its own
/// way. The numbers here are the same with every compiler, on every system and
/// in every version of Headstart, but not those of a long double. docs/design/
/// says how they are made, and which of them other libraries give, too.
///
/// There is no random_device, because that needs an operating system.

namespace headstart {
inline namespace HEADSTART_ABI {

/// The engines that the standard has chosen, with their parameters.
using minstd_rand0 =
    linear_congruential_engine<uint_fast32_t, 16807, 0, 2147483647>;
using minstd_rand =
    linear_congruential_engine<uint_fast32_t, 48271, 0, 2147483647>;
using mt19937 =
    mersenne_twister_engine<uint_fast32_t, 32, 624, 397, 31, 0x9908b0df, 11,
                            0xffffffff, 7, 0x9d2c5680, 15, 0xefc60000, 18,
                            1812433253>;
using mt19937_64 =
    mersenne_twister_engine<uint_fast64_t, 64, 312, 156, 31, 0xb5026f5aa96619e9,
                            29, 0x5555555555555555, 17, 0x71d67fffeda60000, 37,
                            0xfff7eee000000000, 43, 6364136223846793005>;
using ranlux24_base = subtract_with_carry_engine<uint_fast32_t, 24, 10, 24>;
using ranlux48_base = subtract_with_carry_engine<uint_fast64_t, 48, 5, 12>;
using ranlux24 = discard_block_engine<ranlux24_base, 223, 23>;
using ranlux48 = discard_block_engine<ranlux48_base, 389, 11>;
using knuth_b = shuffle_order_engine<minstd_rand0, 256>;
/// The smallest one that is good enough for a game.
using default_random_engine = minstd_rand;

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
