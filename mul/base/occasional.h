/**
@file occasional.h

@brief convenient macros to do certain things sometimes only.

Inspired by Google Logging Library (glog):
http://google-glog.googlecode.com/svn/trunk/doc/glog.html

@ingroup mulBase
*/

#ifndef MUL_BASE_OCCASIONAL_H_
#define MUL_BASE_OCCASIONAL_H_

#include "mul/base/xp/atomic.h"

/// Do the given statement once only.
/// Thread-safe using atomic exchange.
#define MUL_DO_ONCE(...) \
	do { \
		static atomic_int_t __MUL_OCC_ONCE_CNTR = ATOMIC_INT_INIT(0); \
		if (atomic_load(&__MUL_OCC_ONCE_CNTR) == 0) { \
			if (0 == atomic_exchange(&__MUL_OCC_ONCE_CNTR, 1)) { \
				__VA_ARGS__; \
			} \
		} \
	} while (0)

/// Do a given statement the first time, then once very __n__ times.
/// __n__ must be > 1.
/// Thread-safe using atomic fetch_add.
#define MUL_DO_EVERY_N(__n__, ...) \
	do { \
		static atomic_int_t __MUL_OCC_EVERY_N_CNTR = ATOMIC_INT_INIT(0); \
		unsigned int _occ_n = (unsigned int)(__n__); \
		unsigned int _occ_old = \
				(unsigned int)atomic_fetch_add_(&__MUL_OCC_EVERY_N_CNTR, 1); \
		if ((_occ_old % _occ_n) == 0) { \
			__VA_ARGS__; \
		} \
	} while ((void)0, 0)

/// Do a given statement once very __n__ times.
/// Thread-safe using atomic fetch_add.
#define MUL_DO_EVERY_N2(__n__, ...) \
	do { \
		static atomic_int_t __MUL_OCC_EVERY_N_CNTR = ATOMIC_INT_INIT(0); \
		unsigned int _occ_n = (unsigned int)(__n__); \
		unsigned int _occ_old = \
				(unsigned int)atomic_fetch_add_(&__MUL_OCC_EVERY_N_CNTR, 1); \
		if ((_occ_old % _occ_n) == (_occ_n - 1)) { \
			__VA_ARGS__; \
		} \
	} while ((void)0, 0)

/// Do a given statement for the first __n__ times.
/// Thread-safe using atomic fetch_add.
#define MUL_DO_FIRST_N(__n__, ...) \
	do { \
		static atomic_int_t __MUL_OCC_FIRST_N_CNTR = ATOMIC_INT_INIT(0); \
		int _occ_old = atomic_fetch_add_(&__MUL_OCC_FIRST_N_CNTR, 1); \
		if (_occ_old < (__n__)) { \
			__VA_ARGS__; \
		} \
	} while ((void)0, 0)

/// Always do a given statement after __n__ times.
/// Thread-safe using atomic fetch_add.
#define MUL_DO_AFTER_N(__n__, ...) \
	do { \
		static atomic_int_t __MUL_OCC_AFTER_N_CNTR = ATOMIC_INT_INIT(0); \
		int _occ_old = atomic_fetch_add_(&__MUL_OCC_AFTER_N_CNTR, 1); \
		if (_occ_old >= (__n__)) { \
			__VA_ARGS__; \
		} \
	} while ((void)0, 0)

/// Do the given statement once only (single-threaded).
#define MUL_DO_ONCE_ST(...) \
	do { \
		static int __MUL_OCC_ONCE_CNTR_ST = 0; \
		if (__MUL_OCC_ONCE_CNTR_ST == 0) { \
			__MUL_OCC_ONCE_CNTR_ST = 1; \
			__VA_ARGS__; \
		} \
	} while (0)

/// Do a given statement the first time, then once very __n__ times (single-threaded).
#define MUL_DO_EVERY_N_ST(__n__, ...) \
	do { \
		static unsigned int __MUL_OCC_EVERY_N_CNTR_ST = 0; \
		unsigned int _occ_n = (unsigned int)(__n__); \
		unsigned int _occ_old = __MUL_OCC_EVERY_N_CNTR_ST++; \
		if ((_occ_old % _occ_n) == 0) { \
			__VA_ARGS__; \
		} \
	} while ((void)0, 0)

/// Do a given statement once very __n__ times (single-threaded).
#define MUL_DO_EVERY_N2_ST(__n__, ...) \
	do { \
		static unsigned int __MUL_OCC_EVERY_N_CNTR_ST = 0; \
		unsigned int _occ_n = (unsigned int)(__n__); \
		unsigned int _occ_old = __MUL_OCC_EVERY_N_CNTR_ST++; \
		if ((_occ_old % _occ_n) == (_occ_n - 1)) { \
			__VA_ARGS__; \
		} \
	} while ((void)0, 0)

/// Do a given statement for the first __n__ times (single-threaded).
#define MUL_DO_FIRST_N_ST(__n__, ...) \
	do { \
		static int __MUL_OCC_FIRST_N_CNTR_ST = 0; \
		if (__MUL_OCC_FIRST_N_CNTR_ST < (__n__)) { \
			__MUL_OCC_FIRST_N_CNTR_ST++; \
			__VA_ARGS__; \
		} \
	} while ((void)0, 0)

/// Always do a given statement after __n__ times (single-threaded).
#define MUL_DO_AFTER_N_ST(__n__, ...) \
	do { \
		static int __MUL_OCC_AFTER_N_CNTR_ST = 0; \
		if (__MUL_OCC_AFTER_N_CNTR_ST < (__n__)) { \
			__MUL_OCC_AFTER_N_CNTR_ST++; \
		} else { \
			__VA_ARGS__; \
		} \
	} while ((void)0, 0)

#endif  // MUL_BASE_OCCASIONAL_H_
