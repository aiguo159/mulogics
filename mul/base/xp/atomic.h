/**
@defgroup mulXP Cross-Platform library

@ingroup mulBase
*/

/**

@file atomic.h

@brief Cross-platform atomic (int) types for Linux kernel, C11 and C++11.

Notes:
- In the kernel, there are always 2 functions named atomic_XXX and atomic64_XXX
  that work for int and int64 respectively; they are replaced with a single
  function atomic_YYY (which may be atomic_XXX_) implemented using C11 generics.
- Whenever possible, C11/C++11 function names are used; however, if the
  same function name is used in kernel atomics with an accompany atomic64_XXX,
  the function atomic_XXX is redefined as atomic_XXX_.
- In kernel atomics, in some functions a pointer to the atomic variable
  (it works on) appears as the 1st argument, but in some others it appears as
  the 2nd argument. In C11/C++11, the pointer always appears as the first
  argument. C11 convention is being followed here.
- Some atomic APIs in Linux kernel that are not in C11/C++11 stdlib are
  implemented here.

@todo atomic pointer

@todo memory order (barrier)?

@ingroup mulXP
*/

#ifndef MUL_BASE_XP_ATOMIC_H_
#define MUL_BASE_XP_ATOMIC_H_

#ifdef __cplusplus

	#include <atomic>
	#include <cstdint>

	using atomic_int_t = std::atomic_int;
	using atomic_int64_t = std::atomic_int64_t;
	using atomic_flag_t = std::atomic_flag;

	// atomic_init is deprecated in C++20; use atomic_store instead
	#if __cplusplus >= 202002L
		#define atomic_init(__p, __v) std::atomic_store(__p, __v)
	#endif

	/// Atomically adds int value v to *p.
	static inline void atomic_add_(volatile atomic_int_t *p, int v) {
		*p += v;
	}

	/// Atomically adds int value v to *p.
	static inline void atomic_add_(volatile atomic_int64_t *p, int64_t v) {
		*p += v;
	}

	/// Atomically subtracts int value v from *p.
	static inline void atomic_sub_(volatile atomic_int_t *p, int v) {
		*p -= v;
	}

	/// Atomically subtracts int value v from *p.
	static inline void atomic_sub_(volatile atomic_int64_t *p, int64_t v) {
		*p -= v;
	}

	/// Atomically subtracts value v from *p and returns.
	/// @return true if the result is zero, false otherwise.
	static inline bool atomic_sub_and_test_(volatile atomic_int_t *p, int v)
	{
		int old = std::atomic_fetch_sub(p, v);
		return old == v;
	}

	/// Atomically subtracts value v from *p and returns.
	/// @return true if the result is zero, false otherwise.
	static inline bool atomic_sub_and_test_(
		volatile atomic_int64_t *p, int64_t v)
	{
		int64_t old = std::atomic_fetch_sub(p, v);
		return old == v;
	}

	/// Atomically increments value of *p by 1.
	template <typename T>
	static inline void atomic_inc_(volatile T *p) {
		++(*p);
	}

	/// Atomically decrements value of *p by 1.
	template <typename T>
	static inline void atomic_dec_(volatile T *p) {
		--(*p);
	}

	/// Atomically increments *p by 1 and returns.
	/// @return true if the result is 0, false otherwise.
	template <typename T>
	static inline bool atomic_inc_and_test_(volatile T *p) {
		return 0 == (++(*p));
	}

	/// Atomically decrements *p by 1 and returns.
	/// @return true if the result is 0, false otherwise.
	template <typename T>
	static inline bool atomic_dec_and_test_(volatile T *p) {
		return 0 == (--(*p));
	}

	/// Atomically adds v to *p and returns the resulted value of *p.
	static inline int atomic_add_return_(volatile atomic_int_t *p, int v) {
		return *p += v;
	}

	/// Atomically adds v to *p and returns the resulted value of *p.
	static inline int64_t atomic_add_return_(
			volatile atomic_int64_t *p, int64_t v)
	{
		return *p += v;
	}

	/// Atomically subtracts v from *p and returns the resulted value of *p.
	static inline int atomic_sub_return_(volatile atomic_int_t *p, int v)
	{
		return *p -= v;
	}

	/// Atomically subtracts v from *p and returns the resulted value of *p.
	static inline int64_t atomic_sub_return_(
			volatile atomic_int64_t *p, int64_t v)
	{
		return *p -= v;
	}

#else  // __cplusplus

	#ifdef __KERNEL__
		#include <linux/atomic.h>

		typedef atomic_t atomic_int_t;
		typedef atomic64_t atomic_int64_t;
		typedef atomic_t atomic_flag_t;

		/// Initializes an atomic_t to value __v.
		#define ATOMIC_INT_INIT(__v) ATOMIC_INIT(__v)
		/// Initializes an atomic_int64_t to value __v.
		#define ATOMIC_INT64_INIT(__v) ATOMIC64_INIT(__v)

		/// Initializes an atomic_flag_t to false.
		#define ATOMIC_FLAG_INIT ATOMIC_INIT(0)

		/// Initializes atomic __p (pointer) with value __v.
		#define atomic_init(__p, __v) atomic_store(__p, __v)

		#define atomic_load(X) _Generic((X), \
			atomic_int_t *   : atomic_read, \
			atomic_int64_t * : atomic64_read \
		)(X)

		#define atomic_store(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_set, \
			atomic_int64_t * : atomic64_set \
		)(X, Y)

		/// Atomically sets value of *X to be desired and returns its old value.
		#define atomic_exchange(X, desired) _Generic((X), \
			atomic_int_t *   : atomic_xchg, \
			atomic_int64_t * : atomic64_xchg \
		)(X, desired)

		/// Atomically tests value of *X and sets it to desired if its value equals
		/// to expected value in *old; if its value is not what expected, fetch &
		/// store its value in *old.
		/// @param *old: location of expected value to compare and old value of
		///   *X after return.
		/// @return true if old value of X is expected (equals to old),
		///   false otherwise; if true, value of X is set to desired.
		#define atomic_compare_exchange(X, old, desired) _Generic((X), \
			atomic_int_t *   : atomic_try_cmpxchg, \
			atomic_int64_t * : atomic64_try_cmpxchg \
		)(X, old, desired)

		/// Atomically replaces the value of *X with the result of addition of Y to
		/// the old value of *X, and returns the old value of *X.
		/// atomic_fetch_add() in the kernel has different signature than the one
		/// in C11/C++11.
		/// atomic_fetch_add_() is equivalent to atomic_fetch_add() in C11/C++11.
		#define atomic_fetch_add_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_fetch_add, \
			atomic_int64_t * : atomic64_fetch_add \
		)(Y, X)

		/// Atomically replaces the value of *X with the result of subtraction of Y
		/// from the old value of *X, and returns the old value of *X.
		/// atomic_fetch_sub() in the kernel has different signature than the one
		/// in C11/C++11.
		/// atomic_fetch_sub_() is equivalent to atomic_fetch_sub() in C11/C++11.
		#define atomic_fetch_sub_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_fetch_sub, \
			atomic_int64_t * : atomic64_fetch_sub \
		)(Y, X)

		/// Atomically replaces the value of *X with the result of bitwise AND
		/// between the old value of *X and Y, and returns the old value of *X.
		/// atomic_fetch_and_() is equivalent to atomic_fetch_and() in C11/C++11.
		/// Note: atomic_fetch_and() in the kernel has different signature than the
		/// one in C11/C++11.
		#define atomic_fetch_and_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_fetch_and, \
			atomic_int64_t * : atomic64_fetch_and \
		)(Y, X)

		/// Atomically replaces the value of *X with the result of bitwise OR
		/// between the old value of *X and Y, and returns the old value of *X.
		/// atomic_fetch_or_() is equivalent to atomic_fetch_or() in C11/C++11.
		/// Note: atomic_fetch_or() in the kernel has different signature than the
		/// one in C11/C++11.
		#define atomic_fetch_or_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_fetch_or, \
			atomic_int64_t * : atomic64_fetch_or \
		)(Y, X)

		/// Atomically replaces the value of *X with the result of bitwise XOR
		/// between the old value of *X and Y, and returns the old value of *X.
		/// atomic_fetch_xor_() is equivalent to atomic_fetch_xor() in C11/C++11.
		/// Note: atomic_fetch_xor() in the kernel has different signature than the
		/// one in C11/C++11.
		#define atomic_fetch_xor_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_fetch_xor, \
			atomic_int64_t * : atomic64_fetch_xor \
		)(Y, X)

		/// Atomically adds int value Y to *X.
		#define atomic_add_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_add, \
			atomic_int64_t * : atomic64_add \
		)(Y, X)

		/// Atomically subtracts int value Y from *X.
		#define atomic_sub_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_sub, \
			atomic_int64_t * : atomic64_sub \
		)(Y, X)

		/// Atomically subtracts value Y from *X and returns.
		/// @return true if the result is zero, false otherwise.
		#define atomic_sub_and_test_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_sub_and_test, \
			atomic_int64_t * : atomic64_sub_and_test \
		)(Y, X)

		/// Atomically increments value of *X by 1.
		#define atomic_inc_(X) _Generic((X), \
			atomic_int_t *   : atomic_inc, \
			atomic_int64_t * : atomic64_inc \
		)(X)

		/// Atomically decrements value of *X by 1.
		#define atomic_dec_(X) _Generic((X), \
			atomic_int_t *   : atomic_dec, \
			atomic_int64_t * : atomic64_dec \
		)(X)

		/// Atomically increments *X by 1 and returns.
		/// @return true if the result is 0, false otherwise.
		#define atomic_inc_and_test_(X) _Generic((X), \
			atomic_int_t *   : atomic_inc_and_test, \
			atomic_int64_t * : atomic64_inc_and_test \
		)(X)

		/// Atomically decrements *X by 1 and returns.
		/// @return true if the result is 0, false otherwise.
		#define atomic_dec_and_test_(X) _Generic((X), \
			atomic_int_t *   : atomic_dec_and_test, \
			atomic_int64_t * : atomic64_dec_and_test \
		)(X)

		/// Atomically adds Y to *X and returns the resulted value of *X.
		#define atomic_add_return_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_add_return, \
			atomic_int64_t * : atomic64_add_return \
		)(Y, X)

		/// Atomically subtracts Y from *X and returns the resulted value of *X.
		#define atomic_sub_return_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_sub_return, \
			atomic_int64_t * : atomic64_sub_return \
		)(Y, X)

		/// Atomically changes the state of an atomic_flag_t pointed to by p to
		/// clear (false).
		static inline void atomic_flag_clear(atomic_flag_t *p) {
			arch_atomic_set(p, 0);
		}

		/// Atomically changes the state of an atomic_flag_t pointed to by p to
		/// set (true) and returns the previous value.
		static inline bool atomic_flag_test_and_set(atomic_flag_t *p) {
			return arch_atomic_xchg(p, 1);
		}

	#else

		#include <stdatomic.h>
		#include <stdbool.h>
		#include <stdint.h>

		typedef atomic_int atomic_int_t;
		typedef atomic_int_fast64_t atomic_int64_t;
		typedef atomic_flag atomic_flag_t;

		static inline void atomic_add_int(volatile atomic_int_t *p, int v) {
			*p += v;
		}

		static inline void atomic_add_int64(
				volatile atomic_int64_t *p, int64_t v)
		{
			*p += v;
		}

		static inline void atomic_sub_int(volatile atomic_int_t *p, int v) {
			*p -= v;
		}

		static inline void atomic_sub_int64(
				volatile atomic_int64_t *p, int64_t v)
		{
			*p -= v;
		}

		static inline void atomic_inc_int(volatile atomic_int_t *p) {
			++(*p);
		}

		static inline void atomic_inc_int64(volatile atomic_int64_t *p) {
			++(*p);
		}

		static inline void atomic_dec_int(volatile atomic_int_t *p) {
			--(*p);
		}

		static inline void atomic_dec_int64(volatile atomic_int64_t *p) {
			--(*p);
		}

		// Atomically subtracts value v from *p and returns.
		// @return true if the result is zero, false otherwise.
		static inline bool atomic_sub_and_test_int(
				volatile atomic_int_t *p, int v)
		{
			int old = atomic_fetch_sub(p, v);
			return old == v;
		}

		// Atomically subtracts value v from *p and returns.
		// @return true if the result is zero, false otherwise.
		static inline bool atomic_sub_and_test_int64(
				volatile atomic_int64_t *p, int64_t v)
		{
			int64_t old = atomic_fetch_sub(p, v);
			return old == v;
		}

		// Atomically increments *p by 1 and returns.
		// @return true if the result is 0, false otherwise.
		static inline bool atomic_inc_and_test_int(volatile atomic_int_t *p) {
			return 0 == (++(*p));
		}

		// Atomically increments *p by 1 and returns.
		// @return true if the result is 0, false otherwise.
		static inline bool atomic_inc_and_test_int64(volatile atomic_int64_t *p)
		{
			return 0 == (++(*p));
		}

		// Atomically decrements *p by 1 and returns.
		// @return true if the result is 0, false otherwise.
		static inline bool atomic_dec_and_test_int(volatile atomic_int_t *p) {
			return 0 == (--(*p));
		}

		// Atomically decrements *p by 1 and returns.
		// @return true if the result is 0, false otherwise.
		static inline bool atomic_dec_and_test_int64(
				volatile atomic_int64_t *p)
		{
			return 0 == (--(*p));
		}

		// Atomically adds v to *p and returns the resulted value of *p.
		static inline int atomic_add_return_int(
				volatile atomic_int_t *p, int v)
		{
			return *p += v;
		}

		// Atomically adds v to *p and returns the resulted value of *p.
		static inline int64_t atomic_add_return_int64(
				volatile atomic_int64_t *p, int64_t v)
		{
			return *p += v;
		}

		// Atomically subtracts v from *p and returns the resulted value of *p.
		static inline int atomic_sub_return_int(volatile atomic_int_t *p, int v)
		{
			return *p -= v;
		}

		// Atomically subtracts v from *p and returns the resulted value of *p.
		static inline int64_t atomic_sub_return_int64(
				volatile atomic_int64_t *p, int64_t v)
		{
			return *p -= v;
		}

		/// Atomically adds int or int64 value Y to *X.
		#define atomic_add_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_add_int, \
			atomic_int64_t * : atomic_add_int64 \
		)(X, Y)

		/// Atomically subtracts int or int64 value Y from *X.
		#define atomic_sub_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_sub_int, \
			atomic_int64_t * : atomic_sub_int64 \
		)(X, Y)

		/// Atomically subtracts value Y from *X and returns.
		/// @return true if the result is zero, false otherwise.
		#define atomic_sub_and_test_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_sub_and_test_int, \
			atomic_int64_t * : atomic_sub_and_test_int64 \
		)(X, Y)

		/// Atomically increments value of *X by 1.
		#define atomic_inc_(X) _Generic((X), \
			atomic_int_t *   : atomic_inc_int, \
			atomic_int64_t * : atomic_inc_int64 \
		)(X)

		/// Atomically decrements value of *X by 1.
		#define atomic_dec_(X) _Generic((X), \
			atomic_int_t *   : atomic_dec_int, \
			atomic_int64_t * : atomic_dec_int64 \
		)(X)

		/// Atomically increments *X by 1 and returns.
		/// @return true if the result is 0, false otherwise.
		#define atomic_inc_and_test_(X) _Generic((X), \
			atomic_int_t *   : atomic_inc_and_test_int, \
			atomic_int64_t * : atomic_inc_and_test_int64 \
		)(X)

		/// Atomically decrements *X by 1 and returns.
		/// @return true if the result is 0, false otherwise.
		#define atomic_dec_and_test_(X) _Generic((X), \
			atomic_int_t *   : atomic_dec_and_test_int, \
			atomic_int64_t * : atomic_dec_and_test_int64 \
		)(X)

		/// Atomically adds Y to *X and returns the resulted value of *X.
		#define atomic_add_return_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_add_return_int, \
			atomic_int64_t * : atomic_add_return_int64 \
		)(X, Y)

		/// Atomically subtracts Y from *X and returns the resulted value of *X.
		#define atomic_sub_return_(X, Y) _Generic((X), \
			atomic_int_t *   : atomic_sub_return_int, \
			atomic_int64_t * : atomic_sub_return_int64 \
		)(X, Y)

	#endif  // __KERNEL__

#endif  // __cplusplus

#if defined(__cplusplus) || !defined(__KERNEL__)
	// Common for C/C++.

	#define ATOMIC_INT_INIT(v) (v)
	#define ATOMIC_INT64_INIT(v) (v)

	#ifndef __KERNEL__
		// Userspace only - kernel C++ has its own definitions
		#define atomic_compare_exchange atomic_compare_exchange_strong
	#endif

	#define atomic_fetch_add_ atomic_fetch_add
	#define atomic_fetch_sub_ atomic_fetch_sub
	#define atomic_fetch_and_ atomic_fetch_and
	#define atomic_fetch_or_ atomic_fetch_or
	#define atomic_fetch_xor_ atomic_fetch_xor

#endif

#ifdef __KERNEL__
#ifdef __cplusplus
	// Kernel C++ additional definitions
	#define ATOMIC_FLAG_INIT {false}
#endif
#endif

#endif  // MUL_BASE_XP_ATOMIC_H_
