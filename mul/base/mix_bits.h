/**
@file mix_bits.h

@brief Bit mixing functions for hashing.

These are based on Bob Jenkins' lookup3 hash mixing functions.
Useful for hash table seeding, randomization, and combining hash values.

@ingroup mulBase

*/

#ifndef MUL_BASE_MIX_BITS_H_
#define MUL_BASE_MIX_BITS_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Mix three 32-bit values into a single 32-bit result.
/// All three inputs influence the output.
/// @return Mixed result (the final value of c).
uint32_t mul_mix32(uint32_t a, uint32_t b, uint32_t c);

/// Mix three 64-bit values into a single 64-bit result.
/// All three inputs influence the output.
/// @return Mixed result (the final value of c).
uint64_t mul_mix64(uint64_t a, uint64_t b, uint64_t c);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // MUL_BASE_MIX_BITS_H_
