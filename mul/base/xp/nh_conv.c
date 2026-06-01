/*
@file nh_conv.c

Extern declarations for C11 inline functions defined in nh_conv.h.

This file provides the external definitions required by C11 inline semantics,
allowing the mul_* byte-swap functions to be used as function pointers.

*/

#include "mul/base/xp/nh_conv.h"

// Provide external definitions for the inline functions.
// This allows taking their addresses (e.g., for function pointers).
extern inline uint64_t mul_hton_u64(uint64_t x);
extern inline uint64_t mul_ntoh_u64(uint64_t x);
extern inline uint32_t mul_hton_u32(uint32_t x);
extern inline uint32_t mul_ntoh_u32(uint32_t x);
extern inline uint16_t mul_hton_u16(uint16_t x);
extern inline uint16_t mul_ntoh_u16(uint16_t x);
