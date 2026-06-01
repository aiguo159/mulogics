/**
@defgroup mulBase mul.base

@brief Base library.
*/

/**
@file defs.h

@brief Basic common definitions.

@ingroup mulBase
*/

#ifndef MUL_BASE_DEFS_H_
#define MUL_BASE_DEFS_H_

/// ALIGNED
#ifndef ALIGNED
	#ifdef __GNUC__  // gcc, clang
		#define ALIGNED(_n) __attribute__ ((aligned(_n)))
	#elif defined(_MSC_VER)
		#define ALIGNED(_n) __declspec(align(_n))
	#else
		#error "ALIGNED support not known for your compiler"
	#endif
#endif  // ALIGNED

/// PACKED
#ifdef __GNUC__
/// Enclose a struct definition within PACKED() to make it "packed".
	#define PACKED(__Declaration__)  \
			__Declaration__ __attribute__((__packed__))
#else
	#ifdef _MSC_VER
		#define PACKED(__Declaration__)  \
		__pragma(pack(push, 1)) __Declaration__ __pragma(pack(pop))
	#else
		#error "PACKED support not known for your compiler"
	#endif
#endif

/// THREAD_LOCAL: thread-local storage specifier.
/// In kernel mode, expands to nothing and emits a warning.
#ifndef THREAD_LOCAL
	#ifdef __KERNEL__
		#ifdef __GNUC__
			#define THREAD_LOCAL  \
				_Pragma("GCC warning \"THREAD_LOCAL used in kernel context (no-op)\"")
		#else
			#define THREAD_LOCAL  /* no-op in kernel */
		#endif
	#elif defined(__cplusplus)
		// C++11 and later
		#define THREAD_LOCAL thread_local
	#elif defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
		// C11 and later
		#define THREAD_LOCAL _Thread_local
	#elif defined(__GNUC__)
		// GCC/Clang extension
		#define THREAD_LOCAL __thread
	#elif defined(_MSC_VER)
		// MSVC
		#define THREAD_LOCAL __declspec(thread)
	#else
		#error "THREAD_LOCAL support not known for your compiler"
	#endif
#endif  // THREAD_LOCAL

/// Helper TYPE_OF
#ifndef TYPE_OF
	#if defined(__cplusplus)
		// All C++ compilers: use decltype
		#define TYPE_OF(_x) decltype(_x)
	#elif defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 202311L)
		// C23: typeof is standard
		#define TYPE_OF(_x) typeof(_x)
	#elif defined(__GNUC__) || defined(_MSC_VER)
		// GCC/Clang/MSVC: __typeof__ extension
		#define TYPE_OF(_x) __typeof__(_x)
	#else
		#define TYPE_OF(_x) __TYPE_OF_not_supported__
	#endif
#endif  // #ifndef TYPE_OF

// Have "#include <stddef.h>" for offsetof to use CONTAINER_OF.
/// CONTAINER_OF: get pointer to outer struct from pointer to member.
#ifndef CONTAINER_OF
/*
	#ifndef offsetof
		#ifdef __GNUC__
			#define offsetof(outerType, subMember)  \
				__builtin_offsetof(outerType, subMember)
		#else
			#define offsetof(outerType, subMember)  \
				((size_t)((char*)&((outerType*)0)->subMember - (char*)0))
		#endif
	#endif
*/
	#ifdef __GNUC__
		// GCC/Clang: use statement expression for type safety
		#define CONTAINER_OF(varPtr, outerType, subMember) ({  \
			const TYPE_OF(((outerType *)0)->subMember) *memberPtr = (varPtr);  \
			(outerType *)((char *)memberPtr - offsetof(outerType, subMember));})
	#else
		// MSVC and others: simple cast (no type checking on varPtr)
		#define CONTAINER_OF(varPtr, outerType, subMember)  \
			((outerType *)((char *)(varPtr) - offsetof(outerType, subMember)))
	#endif
#endif

// { Performance
#if defined(__GNUC__)
	#ifndef LIKELY
		#define LIKELY(_x)   __builtin_expect(!!(_x), 1)
	#endif
	#ifndef UNLIKELY
		#define UNLIKELY(_x) __builtin_expect(!!(_x), 0)
	#endif
#else
	#ifndef LIKELY
		#define LIKELY(_x)   (_x)
	#endif
	#ifndef UNLIKELY
		#define UNLIKELY(_x) (_x)
	#endif
#endif

#ifndef PREFETCH
	#ifdef __GNUC__
		#define PREFETCH(addr, ...) __builtin_prefetch(addr, ##__VA_ARGS__)
	#elif defined(_MSC_VER)
		#include <intrin.h>
		#define PREFETCH(addr, ...)  \
			_mm_prefetch((const char*)(addr), _MM_HINT_T0)
	#else
		#define PREFETCH(addr, ...) ((void)0)
	#endif
#endif

// }

// Mostly annotation {

/// Use UNUSED_ARG to annotate unused function arguments.
#ifndef UNUSED_ARG
	#ifdef __GNUC__
		#define UNUSED_ARG(_x) __unused_##_x __attribute__ ((__unused__))
	#elif defined(__LCLINT__)
		#define UNUSED_ARG(_x) /*@unused@*/ __unused_##_x
	#elif defined(_MSC_VER)
		#define UNUSED_ARG(_x)  \
			__pragma(warning(suppress:4101)) __unused_##_x
	#elif defined(__cplusplus)
		#define UNUSED_ARG(_x)
	#else
		#define UNUSED_ARG(_x) __unused_##_x
	#endif
#endif  // UNUSED_ARG

/// Use UNUSED_VAR to annotate unused variables.
#ifndef UNUSED_VAR
	#ifdef __GNUC__
		#define UNUSED_VAR(_x) __unused_##_x __attribute__ ((__unused__))
	#elif defined(__LCLINT__)
		#define UNUSED_VAR(_x) /*@unused@*/ _unused_##_x
	#elif defined(_MSC_VER)
		#define UNUSED_VAR(_x)  \
			__pragma(warning(suppress:4100)) _unused_##_x
	#else
		#define UNUSED_VAR(_x) _unused_##_x
	#endif
#endif  // UNUSED_VAR

/// Use UNUSED_VAR to annotate unused variables.
#ifndef NOEFFECT_VAR
	#ifdef __GNUC__
		#define NOEFFECT_VAR(_x) _x __attribute__ ((__unused__))
	#elif defined(__LCLINT__)
		#define NOEFFECT_VAR(_x) /*@unused@*/ _x
	#elif defined(_MSC_VER)
		#define NOEFFECT_VAR(_x)  \
			__pragma(warning(suppress:4100)) _x
	#else
		#define NOEFFECT_VAR(_x) _x
	#endif
#endif  // UNUSED_VAR

/// FORMAT_PRINTF: function with printf-like arguments.
#ifdef __GNUC__
	#define FORMAT_PRINTF(_n_, _m)  \
		__attribute__ ((format(printf, _n_, _m)))
#elif defined(_MSC_VER) && (_MSC_VER >= 1930)
	// MSVC 2022 (v17.0) and later support format attribute
	#define FORMAT_PRINTF(_n_, _m)  \
		[[msvc::format(printf, _n_, _m)]]
#else
	#define FORMAT_PRINTF(_n_, _m)
#endif

// }

// Conditional code inclusion {

// Linux kernel only code.
#ifdef __KERNEL__
	#define LNX_KNL_ONLY(...) __VA_ARGS__
#else
	#define LNX_KNL_ONLY(...)
#endif

// User space only code.
#ifdef __KERNEL__
	#define MUL_USP_ONLY(...)
#else
	#define MUL_USP_ONLY(...) __VA_ARGS__
#endif

// GCC only code.
#ifdef __GNUC__
	#define GCC_ONLY(...) __VA_ARGS__
#else
	#define GCC_ONLY(...)
#endif

// }

#ifndef NULL
	#if defined(__cplusplus) && (__cplusplus >= 201103L)
		#define NULL nullptr
	#elif defined(__cplusplus)
		#define NULL 0
	#else
		#define NULL ((void*)0)
	#endif
#endif

/// common function return code
enum {
	eMulOK = 0,
	eMulErrNone = 0,
	eMulErrGen = -1,  ///< Generic error.
	eMulErrArg = -2,  ///< Error in function call argument(s).
	eMulErrMem = -3,  ///< Memory allocation error.
	eMulErrRange = -4,  ///< Out-of-range error.
	eMulErrNull = -5,  ///< null pointer where non-null is expected.
	eMulErrProg = -6,  ///< Generic programming error.
};

/// MIN_OF2: get the min of 2 values.
/// MAX_OF2: get the max of 2 values.
/// @note Type-safe, no double-evaluation side effects on GCC/Clang and C++11+;
/// may have side effects for other situations.
#ifdef __GNUC__
	// GCC/Clang (C and C++): use statement expression for type safety
	#define MIN_OF2(_x, _y) ({  \
		__typeof__(_x) _min_a = (_x);  \
		__typeof__(_y) _min_b = (_y);  \
		_min_a < _min_b ? _min_a : _min_b; })
	#define MAX_OF2(_x, _y) ({  \
		__typeof__(_x) _max_a = (_x);  \
		__typeof__(_y) _max_b = (_y);  \
		_max_a > _max_b ? _max_a : _max_b; })
#elif defined(__cplusplus) && (__cplusplus >= 201103L)
	// C++11+: use lambda to avoid double evaluation (no header needed)
	#define MIN_OF2(_x, _y)  \
		[&](decltype(_x) _a, decltype(_y) _b) {   \
			return _a < _b ? _a : _b; }((_x), (_y))
	#define MAX_OF2(_x, _y)  \
		[&](decltype(_x) _a, decltype(_y) _b) {   \
			return _a > _b ? _a : _b; }((_x), (_y))
#else
	/// @warning Arguments evaluated twice - avoid side effects (e.g., i++).
	#define MIN_OF2(_x, _y) ((_x)<(_y)?(_x):(_y))
	#define MAX_OF2(_x, _y) ((_x)>(_y)?(_x):(_y))
#endif

// Convenient macros for debugging code {

#ifdef DEBUG

	/**
	Use DBG_ARG to indicate a function argument is used in debug mode only,
	to avoid compiler warning when compiling for non-debug version.

	@code
	int foo(int x, int DBG_ARG(y))
	{
		++x;

		DBG_ONLY(printf("%s: 2nd argument is %d\n", __func__, y));

		return x;
	}

	foo(5, 10);
	@endcode
	*/
	#define DBG_ARG(_v) _v

	/// Declares this variable when debug is enabled.
	///@param _type variable type.
	///@param _name variable name.
	#define DBG_VAR(_type, _name) _type _name

	/// Declares this variable when debug is enabled and assign an value.
	///@param _type variable type.
	///@param _name variable name.
	///@param _v initial value.
	#define DBG_VARX(_type, _name, _v) _type _name=_v

	/// Sets a variable to certain value when debug is enabled.
	#define DBG_SET(_name, _v) _name=(_v)

	/// Puts this code segment here when debug mode is enabled.
	#define DBG_ONLY(...)  __VA_ARGS__

	/// Puts this code segment here when NDEBUG is defined.
	#define NDBG_ONLY(...)

	/// Makes _dbgCode or _ndbgCode active depending if NDEBUG is defined.
	#define IF_NDBG_ELSE(_ndbgCode, _dbgCode) _dbgCode;
	/// Makes _dbgCode or _ndbgCode active depending if debug mode is enabled.
	#define IF_DBG_ELSE(_dbgCode, _ndbgCode) _dbgCode;

#else  // of DEBUG

	#define DBG_ARG UNUSED_ARG

	#define DBG_VAR(_type, _name) ((void)0)
	#define DBG_VARX(_type, _name, _v) ((void)0)
	#define DBG_SET(_name, _v) ((void)0)
	#define DBG_ONLY(...)
	#define NDBG_ONLY(...) __VA_ARGS__
	#define IF_NDBG_ELSE(_ndbgCode, _dbgCode) _ndbgCode;
	#define IF_DBG_ELSE(_dbgCode, _ndbgCode) _ndbgCode;

#endif  // DEBUG

// }

// Code generation macros {

#define MUL_MK_VAR_NAME(_x,_y) _MUL_MK_VAR_NAME_CONCAT(_x,_y)
#define _MUL_MK_VAR_NAME_CONCAT(_x,_y) _x##_y

// From https://www.scs.stanford.edu/~dm/blog/va-opt.html {

// Recursive macro expansion, FOR_EACH.

/// Rescan tokens up to 256 times
#define MUL_EXPAND(_arg)  \
	_MUL_EXPAND1(_MUL_EXPAND1(_MUL_EXPAND1(_MUL_EXPAND1(_arg))))
#define _MUL_EXPAND1(_arg)  \
	_MUL_EXPAND2(_MUL_EXPAND2(_MUL_EXPAND2(_MUL_EXPAND2(_arg))))
#define _MUL_EXPAND2(_arg)  \
	_MUL_EXPAND3(_MUL_EXPAND3(_MUL_EXPAND3(_MUL_EXPAND3(_arg))))
#define _MUL_EXPAND3(_arg)  \
	_MUL_EXPAND4(_MUL_EXPAND4(_MUL_EXPAND4(_MUL_EXPAND4(_arg))))
#define _MUL_EXPAND4(_arg) _arg

#define _MUL_PARENS_WRAP ()

/// Apply _encMacro on each of the token(s) that follows.
/// @note Requires C++20 or C23 for __VA_OPT__ support.
#if (defined(__cplusplus) && (__cplusplus >= 202002L)) ||  \
	(defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 202311L)) ||  \
	(defined(__GNUC__) && !defined(__clang__) && (__GNUC__ >= 8)) ||  \
	(defined(__clang__) && (__clang_major__ >= 6))
	#define MUL_FOR_EACH(_encMacro, ...)  \
		__VA_OPT__(MUL_EXPAND(_MUL_FOR_EACH_HELPER(_encMacro, __VA_ARGS__)))
	#define _MUL_FOR_EACH_HELPER(_encMacro, _a1, ...)  \
		_encMacro(_a1)  \
		__VA_OPT__(_MUL_FOR_EACH_AGAIN _MUL_PARENS_WRAP  \
			(_encMacro, __VA_ARGS__))
	#define _MUL_FOR_EACH_AGAIN() _MUL_FOR_EACH_HELPER
#endif  // __VA_OPT__ support


// doesn't work. Possible to make it work?
/*
#define MUL_FOR_EACH_X(_encMacro, __preArg, ...)  \
__VA_OPT__(MUL_EXPAND(_MUL_FOR_EACH_HELPER_X(_encMacro, __preArg, __VA_ARGS__)))
#define _MUL_FOR_EACH_HELPER_X(_encMacro, __preArg, _a1, ...)  \
_encMacro(__preArg, _a1)  \
__VA_OPT__(_MUL_FOR_EACH_AGAIN_X  \
	_MUL_PARENS_WRAP (_encMacro, __preArg, __VA_ARGS__))
#define _MUL_FOR_EACH_AGAIN_X() _MUL_FOR_EACH_HELPER_X
*/

// }

// }

#include "mul/base/annotations.h"

#endif  // MUL_BASE_DEFS_H_
