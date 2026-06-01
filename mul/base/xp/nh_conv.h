/**
@file nh_conv.h

Host-network byte order conversions.

Provides both macros (for compile-time constant expressions) and inline
functions (for runtime use, leveraging compiler builtins when available).

Network byte order is big-endian.
*/

#ifndef MUL_BASE_XP_NH_CONV_H_
#define MUL_BASE_XP_NH_CONV_H_

// for uint16_t, uint32_t, uint64_t
#if defined(__KERNEL__) || defined(MODULE)
	#include <linux/types.h>
#else
	#ifdef __cplusplus
		#include <cstdint>
	#else
		#include <stdint.h>
	#endif
#endif

#include "mul/base/defs.h"
#include "mul/base/xp/platform.h"

//==============================================================================
// Compiler builtin byte-swap detection
//==============================================================================

#if defined(__GNUC__) || defined(__clang__)
	#define MUL_HAS_BUILTIN_BSWAP 1
#elif defined(_MSC_VER)
	#include <stdlib.h>  // for _byteswap_*
	#define MUL_HAS_MSVC_BSWAP 1
#endif

//==============================================================================
// Macros for compile-time constant expressions (e.g., static initializers)
//==============================================================================

#if MUL_PLTFM_ARCH_LITTLE_ENDIAN

/// Convert 64-bit host to network byte order (compile-time capable).
#define MUL_HTON_U64(x) \
	((uint64_t)( \
		(((uint64_t)(x) >> 56) & 0x00000000000000ffull) | \
		(((uint64_t)(x) >> 40) & 0x000000000000ff00ull) | \
		(((uint64_t)(x) >> 24) & 0x0000000000ff0000ull) | \
		(((uint64_t)(x) >>  8) & 0x00000000ff000000ull) | \
		(((uint64_t)(x) <<  8) & 0x000000ff00000000ull) | \
		(((uint64_t)(x) << 24) & 0x0000ff0000000000ull) | \
		(((uint64_t)(x) << 40) & 0x00ff000000000000ull) | \
		(((uint64_t)(x) << 56) & 0xff00000000000000ull)))

/// Convert 32-bit host to network byte order (compile-time capable).
#define MUL_HTON_U32(x) \
	((uint32_t)( \
		(((uint32_t)(x) >> 24) & 0x000000ff) | \
		(((uint32_t)(x) >>  8) & 0x0000ff00) | \
		(((uint32_t)(x) <<  8) & 0x00ff0000) | \
		(((uint32_t)(x) << 24) & 0xff000000)))

/// Convert 16-bit host to network byte order (compile-time capable).
#define MUL_HTON_U16(x) \
	((uint16_t)(((uint16_t)(x) >> 8) | ((uint16_t)(x) << 8)))

#elif MUL_PLTFM_ARCH_BIG_ENDIAN

#define MUL_HTON_U64(x) ((uint64_t)(x))
#define MUL_HTON_U32(x) ((uint32_t)(x))
#define MUL_HTON_U16(x) ((uint16_t)(x))

#else
#error "Platform endianness not defined"
#endif

/// Network to host is symmetric with host to network.
#define MUL_NTOH_U64(x) MUL_HTON_U64(x)
#define MUL_NTOH_U32(x) MUL_HTON_U32(x)
#define MUL_NTOH_U16(x) MUL_HTON_U16(x)

//==============================================================================
// Inline functions using compiler builtins (optimal codegen)
//
// These use C11 inline semantics: the header provides inline definitions,
// and nh_conv.c provides extern declarations for addressable symbols.
// This allows taking function pointers while still enabling inlining.
//==============================================================================

#if MUL_PLTFM_ARCH_LITTLE_ENDIAN

#if defined(MUL_HAS_BUILTIN_BSWAP)

inline uint64_t mul_hton_u64(uint64_t x) { return __builtin_bswap64(x); }
inline uint64_t mul_ntoh_u64(uint64_t x) { return __builtin_bswap64(x); }
inline uint32_t mul_hton_u32(uint32_t x) { return __builtin_bswap32(x); }
inline uint32_t mul_ntoh_u32(uint32_t x) { return __builtin_bswap32(x); }
inline uint16_t mul_hton_u16(uint16_t x) { return __builtin_bswap16(x); }
inline uint16_t mul_ntoh_u16(uint16_t x) { return __builtin_bswap16(x); }

#elif defined(MUL_HAS_MSVC_BSWAP)

inline uint64_t mul_hton_u64(uint64_t x) { return _byteswap_uint64(x); }
inline uint64_t mul_ntoh_u64(uint64_t x) { return _byteswap_uint64(x); }
inline uint32_t mul_hton_u32(uint32_t x) { return _byteswap_ulong(x); }
inline uint32_t mul_ntoh_u32(uint32_t x) { return _byteswap_ulong(x); }
inline uint16_t mul_hton_u16(uint16_t x) { return _byteswap_ushort(x); }
inline uint16_t mul_ntoh_u16(uint16_t x) { return _byteswap_ushort(x); }

#else
// Fallback to macro implementation
inline uint64_t mul_hton_u64(uint64_t x) { return MUL_HTON_U64(x); }
inline uint64_t mul_ntoh_u64(uint64_t x) { return MUL_NTOH_U64(x); }
inline uint32_t mul_hton_u32(uint32_t x) { return MUL_HTON_U32(x); }
inline uint32_t mul_ntoh_u32(uint32_t x) { return MUL_NTOH_U32(x); }
inline uint16_t mul_hton_u16(uint16_t x) { return MUL_HTON_U16(x); }
inline uint16_t mul_ntoh_u16(uint16_t x) { return MUL_NTOH_U16(x); }

#endif  // builtin detection

#else  // big endian

inline uint64_t mul_hton_u64(uint64_t x) { return x; }
inline uint64_t mul_ntoh_u64(uint64_t x) { return x; }
inline uint32_t mul_hton_u32(uint32_t x) { return x; }
inline uint32_t mul_ntoh_u32(uint32_t x) { return x; }
inline uint16_t mul_hton_u16(uint16_t x) { return x; }
inline uint16_t mul_ntoh_u16(uint16_t x) { return x; }

#endif  // endianness

#endif  // MUL_BASE_XP_NH_CONV_H_
