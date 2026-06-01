/**
@file power2.h

@ingroup mulBase

*/

#ifndef MUL_BASE_POWER2_H_
#define MUL_BASE_POWER2_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Returns 1 if x is a power of 2, else 0.
/// For non-0 x only (0 is not a power of 2).
#ifndef MUL_IS_POWER2
#define MUL_IS_POWER2(x) ((x) != 0 && (((x) & ((x) - 1)) == 0))
#endif

// Cross-platform count-leading-zeros wrappers.
#if defined(__GNUC__) || defined(__clang__)
	// GCC/Clang builtins - O(1) using hardware instructions.
	#define _MUL_CLZ32(x)  __builtin_clz(x)
	#define _MUL_CLZ64(x)  __builtin_clzll(x)
	#define _MUL_HAS_CLZ   1
#elif defined(_MSC_VER)
	#include <intrin.h>
	static inline int _mul_clz32(uint32_t x) {
		unsigned long idx;
		return _BitScanReverse(&idx, x) ? (31 - (int)idx) : 32;
	}
	static inline int _mul_clz64(uint64_t x) {
		unsigned long idx;
		#if defined(_M_X64) || defined(_M_ARM64)
		return _BitScanReverse64(&idx, x) ? (63 - (int)idx) : 64;
		#else
		// 32-bit MSVC: check high then low
		if (_BitScanReverse(&idx, (uint32_t)(x >> 32)))
			return 31 - (int)idx;
		if (_BitScanReverse(&idx, (uint32_t)x))
			return 63 - (int)idx;
		return 64;
		#endif
	}
	#define _MUL_CLZ32(x)  _mul_clz32(x)
	#define _MUL_CLZ64(x)  _mul_clz64(x)
	#define _MUL_HAS_CLZ   1
#else
	#define _MUL_HAS_CLZ   0
#endif

// O(1) implementations using CLZ.
#if _MUL_HAS_CLZ

/// Rounds up the given number to power of 2 (e.g., 5->8, 8->8, 9->16).
/// @return the power of 2 integer that equals to x or >x and <2*x.
/// Note: overflow not checked.
static inline int pwr2_rndup_int(int x) {
	if (x <= 1) return 1;
	return 1 << (32 - _MUL_CLZ32((uint32_t)(x - 1)));
}

/// Rounds up the given number to power of 2 (e.g., 5->8, 8->8, 9->16).
static inline unsigned int pwr2_rndup_uint(unsigned int x) {
	if (x <= 1) return 1;
	return 1U << (32 - _MUL_CLZ32((uint32_t)(x - 1)));
}

/// Rounds up the given number to power of 2 (e.g., 5->8, 8->8, 9->16).
static inline uint16_t pwr2_rndup_u16(uint16_t x) {
	if (x <= 1) return 1;
	// Promote to 32-bit, compute, cast back.
	return (uint16_t)(1U << (32 - _MUL_CLZ32((uint32_t)(x - 1))));
}

/// Rounds up the given number to power of 2 (e.g., 5->8, 8->8, 9->16).
static inline uint32_t pwr2_rndup_u32(uint32_t x) {
	if (x <= 1) return 1;
	return 1U << (32 - _MUL_CLZ32(x - 1));
}

/// Rounds up the given number to power of 2 (e.g., 5->8, 8->8, 9->16).
static inline uint64_t pwr2_rndup_u64(uint64_t x) {
	if (x <= 1) return 1;
	return 1ULL << (64 - _MUL_CLZ64(x - 1));
}

#else  // Fallback: O(log n) loop-based implementation.

#define _MUL_POWER2_ROUNDUP(IntType, x) \
{ if (x <= 0) { return 1; }  \
	if (MUL_IS_POWER2(x)) { return (IntType)x; } \
	IntType nx = 1, ny = (IntType)x; \
	do { ny >>= 1; nx <<= 1; } while (ny > 0); \
	return nx; }

static inline int pwr2_rndup_int(int x)
_MUL_POWER2_ROUNDUP(int, x)

static inline unsigned int pwr2_rndup_uint(unsigned int x)
_MUL_POWER2_ROUNDUP(unsigned int, x)

static inline uint16_t pwr2_rndup_u16(uint16_t x)
_MUL_POWER2_ROUNDUP(uint16_t, x)

static inline uint32_t pwr2_rndup_u32(uint32_t x)
_MUL_POWER2_ROUNDUP(uint32_t, x)

static inline uint64_t pwr2_rndup_u64(uint64_t x)
_MUL_POWER2_ROUNDUP(uint64_t, x)

#endif  // _MUL_HAS_CLZ

#ifdef __cplusplus
}  // extern "C"

namespace mul {

namespace detail {
// Constexpr fallback for compile-time evaluation.
template <typename T>
constexpr inline T pwr2_rndup_loop(T x) {
	if (x <= 1) return 1;
	T nx = 1;
	T ny = x - 1;
	while (ny > 0) { ny >>= 1; nx <<= 1; }
	return nx;
}
}  // namespace detail

/// Rounds up the given number to power of 2 (e.g., 5->8, 8->8, 9->16).
/// @return the power of 2 value that equals to x or >x and <2*x.
/// Note: overflow not checked.
/// Uses O(1) CLZ intrinsics at runtime, falls back to loop for constexpr.
template <typename T>
constexpr inline T pwr2_rndup(T x) {
#if __cpp_lib_is_constant_evaluated >= 201811L
	if (std::is_constant_evaluated()) {
		return detail::pwr2_rndup_loop(x);
	}
#elif __cpp_if_consteval >= 202106L
	if consteval {
		return detail::pwr2_rndup_loop(x);
	}
#endif
	// Runtime path: use O(1) CLZ if available.
#if _MUL_HAS_CLZ
	if (x <= 1) return 1;
	if constexpr (sizeof(T) <= 4) {
		return static_cast<T>(1U << (32
				- _MUL_CLZ32(static_cast<uint32_t>(x - 1))));
	} else {
		return static_cast<T>(1ULL << (64
				- _MUL_CLZ64(static_cast<uint64_t>(x - 1))));
	}
#else
	return detail::pwr2_rndup_loop(x);
#endif
}

}  // namespace mul

#else  // __cplusplus

#define pwr2_rndup_(X) _Generic((X), \
	int      : pwr2_rndup_int, \
	uint16_t : pwr2_rndup_u16, \
	uint32_t : pwr2_rndup_u32, \
	uint64_t : pwr2_rndup_u64 \
)(X)

#endif

#endif  // MUL_BASE_POWER2_H_
