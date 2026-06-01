/**
@file passert.h

@brief Macros for assertions, with run-time "programmable" behavior on assertion
failure and message logging.

Three types of assert:
- MUL_CASSERT: compile-time assert; compiler will throw an error if assertion
	fails.
- MUL_RASSERT/MUL_RASSERT_MSG: run-time assert; present in both debug and
	non-debug build.
- MUL_DASSERT/MUL_DASSERT_MSG: debug assert; present in debug mode only (i.e.,
	NDEBUG not defined).

Additionally,
MUL_PROG_ERR: program error detected.

### How to Customize ASSERT Behaviors
- MUL_KNL_ASSERT_WARN_ONLY
- MUL_KNL_ASSERT_LOG_ONLY
- MUL_DISABLE_RASSERT
- MUL_DISABLE_PROG_ERR
- MUL_DISABLE_DASSERT
- MUL_USE_CLIB_ASSERT
- MUL_CLIB_ASSERT_ONLY
- MUL_ON_ASSERT_FAIL
- MUL_ON_PROG_ERR

@todo

@ingroup mulBase
*/

// @todo enable kernel panic when assertion fails.

#ifndef MUL_BASE_PASSERT_H_
#define MUL_BASE_PASSERT_H_

#ifdef __KERNEL__
#ifdef __cplusplus
#include "mul/linux/kernel/knl_bug.h"
#else
#include <asm/bug.h>
#endif
#else
#include <stdio.h>
#endif

#include "defs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void(mulAssertLogFn_t)(void* pCtxt, const char* psExpr,
		const char* psFnName, const char* psFile, int nLine);

typedef void(mulAssertMsgLogFn_t)(void* pCtxt, const char* psExpr,
		const char* psFnName, const char* psFile, int nLine,
		const char* psFmt, ...) FORMAT_PRINTF(6, 7);

typedef void(mulProgErrLogFn_t)(void* pCtxt, const char* psFnName,
		const char* psFile, int nLine, const char* psFmt, ...)
		FORMAT_PRINTF(5, 6);

typedef struct {
	void* pCtxt;
	mulAssertLogFn_t* pf_assert_log;
	mulAssertMsgLogFn_t* pf_assert_msg_log;
	mulProgErrLogFn_t* pf_prog_err_log;
} mulAssertLogger_t;

#define MUL_ASSERT_LOGGER_INIT_G(  \
		_ctxt, assert_log, assert_msg_log, prog_err_log)  \
	{ .pCtxt = _ctxt,  \
		.pf_assert_log = assert_log,  \
		.pf_assert_msg_log = assert_msg_log,  \
		.pf_prog_err_log = prog_err_log }

#define MUL_ASSERT_LOGGER_INIT (mulAssertLogger_t) MUL_ASSERT_LOGGER_INIT_G

/// Set custom log logger.
void mul_assert_set_logger(mulAssertLogger_t* logger);

/// Set to use dummy logger (i.e., nothing will be logged).
void mul_assert_set_dummy_logger(void);

/// Set to use logger that logs to console (printf or printk).
void mul_assert_set_log2console(void);

#ifndef __KERNEL__

// Applicable for user-space only.

/// Set to use default log2stderr logger.
void mul_assert_set_log2stderr(void);

/// Set to use default log2file logger, using given file as destination.
void mul_assert_set_log2file(FILE* pf);

#endif

#include "_priv/_assert_priv.h"

#ifdef __cplusplus
} // extern "C"
#endif

#endif // MUL_BASE_PASSERT_H_

// The following are not enclosed in a header-guard block by design --
// so ASSERT behavior can be changed within a single compiling unit.

#undef MUL_DASSERT
#undef MUL_DASSERT_MSG
#undef MUL_RASSERT
#undef MUL_RASSERT_MSG
#undef MUL_PROG_ERR

#if defined(MUL_DISABLE_DASSERT) || !defined(DEBUG)
#define MUL_DASSERT(_expr) ((void)0)
#define MUL_DASSERT_MSG(_expr, ...) ((void)0)
#endif

#ifdef MUL_DISABLE_RASSERT
#define MUL_RASSERT(_expr) ((void)0)
#define MUL_RASSERT_MSG(_expr, ...) ((void)0)
#endif

#ifdef MUL_DISABLE_PROG_ERR
#define MUL_PROG_ERR(...) ((void)0)
#endif

#if defined(__KERNEL__) && defined(MUL_KNL_ASSERT_WARN_ONLY)
// Just use WARN for assertion failure if it is in the kernel
// and MUL_KNL_ASSERT_WARN_ONLY is explicitly defined.

#ifdef __cplusplus

#if defined(DEBUG) && !defined(MUL_DISABLE_DASSERT)
#define MUL_DASSERT(_expr)  \
	if (UNLIKELY(!(_expr))) {  \
		lnx_knl_warn();  \
	}
#define MUL_DASSERT_MSG(_expr, ...)  \
	if (UNLIKELY(!(_expr))) {  \
		lnx_knl_warn_msg(__VA_ARGS__);  \
	}
#endif

#ifndef MUL_DISABLE_RASSERT
#define MUL_RASSERT(_expr)  \
	if (UNLIKELY(!(_expr))) {  \
		lnx_knl_warn();  \
	}
#define MUL_RASSERT_MSG(_expr, ...)  \
	if (UNLIKELY(!(_expr))) {  \
		lnx_knl_warn_msg(__VA_ARGS__);  \
	}
#endif

#ifndef MUL_DISABLE_PROG_ERR
#define MUL_PROG_ERR(...)  \
	do {  \
		lnx_knl_warn_msg(__VA_ARGS__);  \
	} while (0)
#endif

#else
#if defined(DEBUG) && !defined(MUL_DISABLE_DASSERT)
#define MUL_DASSERT(_expr) WARN_ON(!(_expr))
#define MUL_DASSERT_MSG(_expr, ...) WARN(!(_expr), __VA_ARGS__)
#endif

#ifndef MUL_DISABLE_RASSERT
#define MUL_RASSERT(_expr) WARN_ON(!(_expr))
#define MUL_RASSERT_MSG(_expr, ...) WARN(!(_expr), __VA_ARGS__)
#endif

#ifndef MUL_DISABLE_PROG_ERR
#define MUL_PROG_ERR(...) WARN(1, __VA_ARGS__)
#endif
#endif

#else // defined(__KERNEL__) && defined(MUL_KNL_ASSERT_WARN_ONLY)

#ifdef __KERNEL__
#ifdef MUL_KNL_ASSERT_LOG_ONLY

#ifndef MUL_ON_ASSERT_FAIL
// Log message only on assertion failure
#define MUL_ON_ASSERT_FAIL() ((void)0)
#endif
#ifndef MUL_ON_PROG_ERR
#define MUL_ON_PROG_ERR() ((void)0)
#endif

#else // default, log & BUG()
#ifdef __cplusplus
#ifndef MUL_ON_ASSERT_FAIL
#define MUL_ON_ASSERT_FAIL() lnx_knl_bug()
#endif
#ifndef MUL_ON_PROG_ERR
#define MUL_ON_PROG_ERR() lnx_knl_bug()
#endif
#else
#ifndef MUL_ON_ASSERT_FAIL
#define MUL_ON_ASSERT_FAIL() BUG()
#endif
#ifndef MUL_ON_PROG_ERR
#define MUL_ON_PROG_ERR() BUG()
#endif
#endif
#endif

#else // __KERNEL__
// user space

#ifdef MUL_USE_CLIB_ASSERT
#include <assert.h>
#define MUL_ON_ASSERT_FAIL() assert(0)
#endif

/// Define MUL_ON_ASSERT_FAIL to specify what to do when assertion fails.
/// Default: abort().
#ifndef MUL_ON_ASSERT_FAIL
#include <stdlib.h> // abort()
#define MUL_ON_ASSERT_FAIL() abort()
#endif

// Define MUL_ON_PROG_ERR to specify what to do when program error happens,
// after a message is logged.
// Default: do nothing in non-debug mode, abort() in debug mode.
#ifndef MUL_ON_PROG_ERR

#if defined(NDEBUG)
#define MUL_ON_PROG_ERR() ((void)0)
#else
#include <stdlib.h> // abort()
#define MUL_ON_PROG_ERR() abort()
#endif // defined(NDEBUG)

#endif // MUL_ON_PROG_ERR

#endif // __KERNEL__

#if !defined(__KERNEL__) && defined(MUL_CLIB_ASSERT_ONLY)
// User space, use clib's assert only -- no user message will be logged.

#include <assert.h>

#if defined(DEBUG) && !defined(MUL_DISABLE_DASSERT)
#define MUL_DASSERT(__expr) assert(__expr)
#define MUL_DASSERT_MSG(__expr, ...) assert(__expr)
#endif

#ifndef MUL_DISABLE_RASSERT
#define MUL_RASSERT(__expr) assert(__expr)
#define MUL_RASSERT_MSG(__expr, ...) assert(__expr)
#endif

#ifndef MUL_DISABLE_PROG_ERR
#define MUL_PROG_ERR(...) assert(0)
#endif

#else // !defined(__KERNEL__) && defined(MUL_CLIB_ASSERT_ONLY)

#if defined(DEBUG) && !defined(MUL_DISABLE_DASSERT)
#define MUL_DASSERT(_expr)  \
	if (!(_expr)) {  \
		_MUL_ASSERT_LOG(#_expr, __func__, __FILE__, __LINE__);  \
		MUL_ON_ASSERT_FAIL();  \
	}

#define MUL_DASSERT_MSG(_expr, ...)  \
	if (!(_expr)) {  \
		_MUL_ASSERT_LOG_MSG(  \
			#_expr, __func__, __FILE__, __LINE__, __VA_ARGS__);  \
		MUL_ON_ASSERT_FAIL();  \
	}
#endif

#ifndef MUL_DISABLE_RASSERT
#define MUL_RASSERT(_expr)  \
	if (!(_expr)) {  \
		_MUL_ASSERT_LOG(#_expr, __func__, __FILE__, __LINE__);  \
		MUL_ON_ASSERT_FAIL();  \
	}

#define MUL_RASSERT_MSG(_expr, ...)  \
	if (!(_expr)) {  \
		_MUL_ASSERT_LOG_MSG(  \
			#_expr, __func__, __FILE__, __LINE__, __VA_ARGS__);  \
		MUL_ON_ASSERT_FAIL();  \
	}

#endif

#ifndef MUL_DISABLE_PROG_ERR
#define MUL_PROG_ERR(...)  \
	do {  \
		_MUL_PROG_ERR_LOG(__func__, __FILE__, __LINE__, __VA_ARGS__);  \
		MUL_ON_PROG_ERR();  \
	} while (0)

#endif

#endif // !defined(__KERNEL__) && defined(MUL_CLIB_ASSERT_ONLY)

#endif // defined(__KERNEL__) && defined(MUL_KNL_ASSERT_WARN_ONLY)

