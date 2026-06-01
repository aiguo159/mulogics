/**
@file log.h

Mul logging API.

See log/logger_printf_sanity.c for examples of how to use logging APIs.

@warning Security: Never pass untrusted strings directly as the format argument.
Format string attacks can occur if user-controlled input is used as
the format string. Always use: `mul_log(mod, lvl, "%s", untrusted_string)`
instead of: `mul_log(mod, lvl, untrusted_string)`

@ingroup mulLog
*/

#ifndef MUL_BASE_LOG_H_
#define MUL_BASE_LOG_H_

//#include <stddef.h>

#include "mul/base/log_common.h"

#ifdef __cplusplus
extern "C" {
#endif

// function type definitions {

struct _mulLogger;
struct _mulLogModule;

/** Type of function that generates a tag for logging.

@param pCxt: context of the tag function.
@param pLogMod: log module.
@param pAttr: log attributes.
@param pTagBuf: buffer to write log tag to.
@param nBufSz: max # of bytes that can be to write to the buffer (including
	terminating '\0').
@return length of the tag (>=0), or < 0 to indicate log message
	should be filtered.
*/
typedef int (mulLogTagFn_t)(void *pCxt, struct _mulLogModule *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz);

/** Type of function that gets a log-context from logger for logging.

@param pLogMod: log module to get log context.
@param pTagBuf: buffer to write log tag to.
@param nBufSz: max # of bytes that can be to write to the buffer (including
	terminating '\0').

@return non-NULL: pointer to a log-context (passed to mulLogWriteMssgFn_t etc.)
	for writing log messages; NULL: log message should be ignored.
*/
typedef void* (mulLogCtxFn_t)(struct _mulLogger *pLogger,
		struct _mulLogModule *pLogMod, const mulLogAttr_t *pAttr,
		char *pTagBuf, int nBufSz, int *tagLen);

/** Type of function that writes a log message.

@param pCxt: pointer to log context.
@param psTag: message tag.
@param fmt: format string as printf(), followed by variable numbers of
	arguments.
*/
typedef void (mulLogWriteMssgFn_t)(void *pCxt, const mulLogAttr_t *pAttr,
		const char *psTag, const char *fmt, ...);

/// Type of "flush" function to commit logs that are buffered.
typedef void (mulLogFlushFn_t)(void *pCxt);

/// Printf-like function with an additional context argument.
typedef void (mulLogPrintfFn_t)(void *pCxt, const char *fmt, ...);

/// Type of function that writes part of a message sequence.
typedef mulLogPrintfFn_t mulLogWritePartFn_t;

/// Type of function that is called after having finished logging
/// a message sequence.
typedef void (mulLogPostSeqFn_t)(void *pCxt);

/// Type of function to format-print a buffer, using an "extended printf"
/// function.
/// @param pCxt: pointer to log context to be passed to pf.
/// @param pf: print function.
/// @param pBuf: buffer to print.
/// @param uLen: length of data in bytes to print.
typedef void (mulBufPrintFn_t)(void *pCxt, mulLogPrintfFn_t *pf,
		const void *pBuf, unsigned int uLen);

// } function type definitions

// struct type definitions {

/// Definition of logger.
/// The following "member functions" must be thread-safe:
/// log_mssg_fn, log_flush_fn, log_seq_start_fn, log_part_fn, log_seq_done_fn.
/// If a logger maintains internal state (accessed via pLoggerCxt), it must
/// guarantee thread-safety of data access.
/// Function tag_gen_fn must be thread-safe regarding access to data accessed
/// via pTagCxt (if any).
typedef struct _mulLogger {
	/// Function to get log context from a logger.
	mulLogCtxFn_t *get_cxt_fn;

	/// Pointer to tag function context.
	/// Not used by the logging API implementation itself, may be used by
	/// a logger implementation.
	void *pTagCxt;

	/// Pointer to a tag generator function.
	/// Note: the logging API implementation itself doesn't call this function;
	/// it is up to get_ctx_fn to (or not to) invoke this.
	mulLogTagFn_t *tag_gen_fn;

	/// Pointer to logger specific data (context).
	void *pLoggerCxt;

	/// Function to log a message.
	mulLogWriteMssgFn_t *log_mssg_fn;

	/// Log flush function.
	mulLogFlushFn_t *log_flush_fn;

	/// Function to start a message sequence (multi-step logging).
	mulLogWriteMssgFn_t *log_seq_start_fn;

	/// Function to log part of a message sequence (multi-step logging).
	mulLogWritePartFn_t *log_part_fn;

	/// Function to signal end of a message sequence (multi-step logging).
	mulLogPostSeqFn_t *log_seq_done_fn;

	/// Function to format-print buffer.
	mulBufPrintFn_t *buf_printf_fn;

	/// ID of the logger
	const char *psLoggerId;

} mulLogger_t;

/// Definition of log module.
typedef struct _mulLogModule {
	/// A short name of the module.
	const char *psName;

	/// Description of the module.
	const char *psDesp;

	/// Log severity level.
	int nLogLvl;

	/// Debug log severity level.
	int nDbgLvl;

	// "Naturally" aligned at word boundary; thread-safe regarding assignment
	// (write) and get (read).
	/// Always-on logger; Must never be NULL.
	const mulLogger_t *pAonLogger;

	// "Naturally" aligned at word boundary; thread-safe regarding assignment
	// (write) and get (read).
	/// Debug logger; Must never be NULL.
	const mulLogger_t *pDbgLogger;

	/// Extension data
	const void *pXt;

	/// Module hash/flag, to be used by log module manager.
	union {
		//uint32_t
		unsigned u32Hash;
		int nFlag;
	};

} mulLogModule_t;

#define MUL_LOGGER_INIT(__cxt_fn, __tagCxt, __tag_fn, __loggerCxt,  \
		__mssg_fn, __flush_fn, __seq_start_fn, __part_fn, __seq_done_fn,  \
		__buf_pf, __id)  \
(mulLogger_t) {  \
	.get_cxt_fn = __cxt_fn,  \
	.pTagCxt = __tagCxt,  \
	.tag_gen_fn = __tag_fn,  \
	.pLoggerCxt = __loggerCxt,  \
	.log_mssg_fn = __mssg_fn,  \
	.log_flush_fn = __flush_fn,  \
	.log_seq_start_fn = __seq_start_fn,  \
	.log_part_fn = __part_fn,  \
	.log_seq_done_fn = __seq_done_fn,  \
	.buf_printf_fn = __buf_pf,  \
	.psLoggerId = __id  \
}

/// Log module initializer.
#define MUL_LOG_MODU_INIT(__name, __desp, __logLvl, __dbgLvl,  \
		__aonLogger, __dbgLogger, __xt)  \
(mulLogModule_t){  \
	.psName = __name,  \
	.psDesp = __desp,  \
	.nLogLvl = __logLvl,  \
	.nDbgLvl = __dbgLvl,  \
	.pAonLogger = __aonLogger,  \
	.pDbgLogger = __dbgLogger,  \
	.pXt = __xt,  \
	.nFlag = 0  \
}

// } struct type definitions

// constant definitions {

// You may define your own values to overwrite the default
#ifndef MUL_LOG_TAG_LEN_MAX

/// Maximum # of bytes a log tag may have, including terminating '\0'.
#define MUL_LOG_TAG_LEN_MAX 128
#else
	#if (MUL_LOG_TAG_LEN_MAX < 32)
		#warning "MUL_LOG_TAG_LEN_MAX defined may be too short (<32)"
	#endif
#endif

// } constant definitions

// Log module API {

/// Set the flag of a log module.
///@param pLogMod: pointer to the log module.
///@param nFlag: flag to set to.
///@return eMulOK on success, < 0 otherwise.
int mul_logmod_set_flag(mulLogModule_t *pLogMod, int nFlag);

/// Set the log levels of a log module.
///@param pLogMod pointer to the log module.
///@param nLvl log level to set to.
///@return eMulOK on success, < 0 otherwise.
int mul_logmod_set_lvl(mulLogModule_t *pLogMod, int logLvl, int dbgLvl);

/// Set loggers of a log module.
int mul_logmod_set_logger(mulLogModule_t *pLogMod, mulLogger_t *pAonLogger,
		mulLogger_t *pDbgLogger);

/// Update the name and description of a log module.
///@return eMulOK on success, < 0 otherwise.
int mul_logmod_update(mulLogModule_t *pLogMod, const char *psName,
		const char *psDesp);

/// Print out information about a log module.
///@param pLogMod: pointer to the log module.
///@param pCxt: pointer to context data of printing function pf.
///@param pf: print function to be used to print the information.
///@return eMulOK on success, < 0 otherwise.
int mul_logmod_print(const mulLogModule_t *pLogMod, void *pCxt,
		mulLogPrintfFn_t *pf);

// } log module API

// Logger API {

int mul_logger_set_tag_fn(mulLogger_t *pLogger, void *pXt, mulLogTagFn_t *t_fn);

int mul_logger_set_cxt_fn(mulLogger_t *pLogger, mulLogCtxFn_t *t_fn);

// } Logger API

// Logging API {

#include "_priv/_log.h"

/// Test to see if logging is enabled for the given level of the given module.
#define MUL_LOG_SHOULD(__pLogMod, __nLvl) ( (__pLogMod)->nLogLvl >= (__nLvl) )

/** Log a message.
@param __pLogMod: pointer to the log module
@param __nLvl: integer log level
@param ...: additional (message) arguments in the same format as for printf().

Note: __nLvl must be an integer literal between 0 and 10, or an enum log level
defined in mulLogLvl_t.
*/
#define mul_log(__pLogMod, __nLvl, ...)  \
mul_log_##__nLvl(__pLogMod, __VA_ARGS__)

/** Log a message if the given condition is true.

Note: the given __condition is evaluated first before anything else
(e.g., log level.
*/
#define mul_log_if(__condition, __pLogMod, __nLvl, ...)  \
if (__condition) { mul_log_##__nLvl(__pLogMod, __VA_ARGS__); }

/** Log a message.

Use this one if you must use a variable __nLvl instead of an integer literal.
Log message strings in this one can't be stripped out,
and it is slightly slower.
*/
#define mul_log_v(__pLogMod, __nLvl, ...)  \
_mul_log_do_v((__pLogMod)->pAonLogger, __pLogMod,  \
		(__pLogMod)->nLogLvl, __nLvl, __VA_ARGS__)

/// Log a message if the given __condition is true, with a log-level variable.
/// Log message strings in this one can't be stripped out,
/// and it is slightly slower.
#define mul_log_if_v(__condition, __pLogMod, __nLvl, ...)  \
if ((__condition)) {   \
	_mul_log_do_v((__pLogMod)->pAonLogger, __pLogMod,  \
			(__pLogMod)->nLogLvl, __nLvl, __VA_ARGS__);  \
}

/** Log a buffer.

@param __pLogMod: pointer to the log module.
@param __nLvl: log level.
@param __pBuf: buffer to log.
@param __uLen: # of bytes to log.
@param ...: message that will be logged first, in the format of printf().
*/
#define mul_log_buf(__pLogMod, __nLvl, __pBuf, __uLen, ...)\
if (MUL_LOG_SHOULD((__pLogMod), __nLvl)) { \
	_mul_log_buf_do((__pLogMod)->pAonLogger, __pLogMod,  \
			__nLvl, __pBuf, __uLen, __VA_ARGS__); \
}

#define mul_log_buf_v(__pLogMod, __nLvl, __pBuf, __uLen, ...)\
if (MUL_LOG_SHOULD((__pLogMod), __nLvl)) { \
	_mul_log_buf_do_v((__pLogMod)->pAonLogger, __pLogMod,  \
			__nLvl, __pBuf, __uLen, __VA_ARGS__); \
}

#define mul_log_flush(__pLogMod)  \
do {(__pLogMod)->pAonLogger->log_flush_fn((__pLogMod)->pAonLogger->pLoggerCxt);\
} while(0)

/** Define this (before the inclusion of this file) to strip out the log
statement and log message strings of log statements with log level
at or above this.

E.g., if MUL_LOG_STRIP_LVL is 7, then mul_log_x() will be stripped out
for x>=7.

This doesn't work for mul_log_v() or mul_log_if_v().

Borrowed this idea from a similar feature in Google Logging Library (glog).
http://google-glog.googlecode.com/svn/trunk/doc/glog.html
*/
#ifndef MUL_LOG_STRIP_LVL
#define MUL_LOG_STRIP_LVL 11
#endif

#if MUL_LOG_STRIP_LVL > 0
/// Log at level 0
#define mul_log_0(__pLogMod, ...)   \
_mul_log_do((__pLogMod)->pAonLogger, __pLogMod,  \
		(__pLogMod)->nLogLvl, 0, __VA_ARGS__)
#else
#define mul_log_0(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 1
/// Log at level 1
#define mul_log_1(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pAonLogger, __pLogMod,  \
		(__pLogMod)->nLogLvl, 1, __VA_ARGS__)
#else
#define mul_log_1(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 2
/// Log at level 2
#define mul_log_2(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pAonLogger, __pLogMod,  \
		(__pLogMod)->nLogLvl, 2, __VA_ARGS__)
#else
#define mul_log_2(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 3
/// Log at level 3
#define mul_log_3(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pAonLogger, __pLogMod,  \
		(__pLogMod)->nLogLvl, 3, __VA_ARGS__)
#else
#define mul_log_3(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 4
/// Log at level 4
#define mul_log_4(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pAonLogger, __pLogMod,  \
		(__pLogMod)->nLogLvl, 4, __VA_ARGS__)
#else
#define mul_log_4(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 5
/// Log at level 5
#define mul_log_5(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pAonLogger, __pLogMod,  \
		(__pLogMod)->nLogLvl, 5, __VA_ARGS__)
#else
#define mul_log_5(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 6
/// Log at level 6
#define mul_log_6(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pAonLogger, __pLogMod,  \
		(__pLogMod)->nLogLvl, 6, __VA_ARGS__)
#else
#define mul_log_6(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 7
/// Log at level 7
#define mul_log_7(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pAonLogger, __pLogMod,  \
		(__pLogMod)->nLogLvl, 7, __VA_ARGS__)
#else
#define mul_log_7(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 8
/// Log at level 8
#define mul_log_8(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pAonLogger, __pLogMod,  \
		(__pLogMod)->nLogLvl, 8, __VA_ARGS__)
#else
#define mul_log_8(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 9
/// Log at level 9
#define mul_log_9(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pAonLogger, __pLogMod,  \
		(__pLogMod)->nLogLvl, 9, __VA_ARGS__)
#else
#define mul_log_9(__pLogMod, ...) do{}while(0)
#endif

#if MUL_LOG_STRIP_LVL > 10
/// Log at level 10
#define mul_log_10(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pAonLogger, __pLogMod,  \
		(__pLogMod)->nLogLvl, 10, __VA_ARGS__)
#else
#define mul_log_10(__pLogMod, ...) do{}while(0)
#endif

/// Log at the lowest level so it is always logged
/// (unless log level is set to MUL_DONT_LOG).
#define mul_log_ALWAYS   mul_log_0
/// Log at level eLogLvlFatal
#define mul_log_FATAL    mul_log_0
/// Log at level eLogLvlAlert
#define mul_log_ALERT    mul_log_1
/// Log at level eLogLvlCritical
#define mul_log_CRITICAL mul_log_2
/// Log at level eLogLvlError
#define mul_log_ERROR    mul_log_3
/// Log at level eLogLvlWarning
#define mul_log_WARNING  mul_log_4
/// Log at level eLogLvlNotice
#define mul_log_NOTICE   mul_log_5
/// Log at level eLogLvlInfo
#define mul_log_INFO     mul_log_6
/// Log at level eLogLvlDbg
#define mul_log_DBG      mul_log_7
/// Log at level eLogLvlVerbose
#define mul_log_VERBOSE  mul_log_8
/// Log at level eLogLvlXtra1
#define mul_log_XTRA_1   mul_log_9
/// Log at level eLogLvlXtra2
#define mul_log_XTRA_2   mul_log_10
/// Log at level eLogLvlLowest
#define mul_log_LOWEST   mul_log_10

// API for debug log: mu_dbg() and mul_dbg_XXX()
#ifdef DEBUG

/// Test to see if logging is enabled for the given level of the given module.
#define MUL_DBG_SHOULD(__pLogMod, __nLvl) ((__pLogMod)->nDbgLvl >= (__nLvl))

/** Log a debug message.
@param __pLogMod: pointer to the log module
@param __nLvl: integer log level
@param ...: additional (message) arguments in the same format as for printf().

Note: __nLvl must be an integer literal between 0 and 10, or a macro log level
defined in mulLogLvl_t.
*/
#define mul_dbg(__pLogMod, __nLvl, ...)  \
mul_dbg_##__nLvl(__pLogMod, __VA_ARGS__)

/** Log a message if the given condition is true.

Note: the given __condition is evaluated first before anything else
(e.g., log level.
*/
#define mul_dbg_if(__condition, __pLogMod, __nLvl, ...)  \
if (__condition) { mul_dbg_##__nLvl(__pLogMod, __VA_ARGS__); }

/** Log a message.

Use this one if you must use a variable __nLvl instead of an integer literal.
Log message strings in this one can't be stripped out.
*/
#define mul_dbg_v(__pLogMod, __nLvl, ...)  \
_mul_log_do_v((__pLogMod)->pDbgLogger, __pLogMod,  \
		(__pLogMod)->nDbgLvl, __nLvl, __VA_ARGS__)

/// Log a message if the given __condition is true, with a log-level variable.
#define mul_dbg_if_v(__condition, __pLogMod, __nLvl, ...)  \
if ((__condition)) {   \
	_mul_log_do_v((__pLogMod)->pDbgLogger, __pLogMod,  \
			(__pLogMod)->nDbgLvl, __nLvl, __VA_ARGS__);  \
}

/** Log a buffer.

@param __pLogMod: pointer to the log module.
@param __nLvl: log level.
@param __pBuf: buffer to log.
@param __uLen: # of bytes to log.
@param ...: message that will be logged first, in the format of printf().
*/
#define mul_dbg_buf(__pLogMod, __nLvl, __pBuf, __uLen, ...)  \
if (MUL_DBG_SHOULD((__pLogMod), __nLvl)) { \
	_mul_log_buf_do((__pLogMod)->pDbgLogger, __pLogMod,  \
			__nLvl, __pBuf, __uLen, __VA_ARGS__); \
}

#define mul_dbg_flush(__pLogMod)  \
(__pLogMod)->pDbgLogger->log_flush_fn((__pLogMod)->pDbgLogger->pLoggerCxt)

#ifndef MUL_DBG_STRIP_LVL
#define MUL_DBG_STRIP_LVL 11
#endif

#if MUL_DBG_STRIP_LVL > 0
/// Log at level 0
#define mul_dbg_0(__pLogMod, ...)   \
_mul_log_do((__pLogMod)->pDbgLogger, __pLogMod,  \
		(__pLogMod)->nDbgLvl, 0, __VA_ARGS__)
#else
#define mul_dbg_0(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 1
/// Log at level 1
#define mul_dbg_1(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pDbgLogger, __pLogMod,  \
		(__pLogMod)->nDbgLvl, 1, __VA_ARGS__)
#else
#define mul_dbg_1(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 2
/// Log at level 2
#define mul_dbg_2(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pDbgLogger, __pLogMod,  \
		(__pLogMod)->nDbgLvl, 2, __VA_ARGS__)
#else
#define mul_dbg_2(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 3
/// Log at level 3
#define mul_dbg_3(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pDbgLogger, __pLogMod,  \
		(__pLogMod)->nDbgLvl, 3, __VA_ARGS__)
#else
#define mul_dbg_3(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 4
/// Log at level 4
#define mul_dbg_4(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pDbgLogger, __pLogMod,  \
		(__pLogMod)->nDbgLvl, 4, __VA_ARGS__)
#else
#define mul_dbg_4(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 5
/// Log at level 5
#define mul_dbg_5(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pDbgLogger, __pLogMod,  \
		(__pLogMod)->nDbgLvl, 5, __VA_ARGS__)
#else
#define mul_dbg_5(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 6
/// Log at level 6
#define mul_dbg_6(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pDbgLogger, __pLogMod,  \
		(__pLogMod)->nDbgLvl, 6, __VA_ARGS__)
#else
#define mul_dbg_6(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 7
/// Log at level 7
#define mul_dbg_7(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pDbgLogger, __pLogMod,  \
		(__pLogMod)->nDbgLvl, 7, __VA_ARGS__)
#else
#define mul_dbg_7(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 8
/// Log at level 8
#define mul_dbg_8(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pDbgLogger, __pLogMod,  \
		(__pLogMod)->nDbgLvl, 8, __VA_ARGS__)
#else
#define mul_dbg_8(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 9
/// Log at level 9
#define mul_dbg_9(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pDbgLogger, __pLogMod,  \
		(__pLogMod)->nDbgLvl, 9, __VA_ARGS__)
#else
#define mul_dbg_9(__pLogMod, ...) do{}while(0)
#endif

#if MUL_DBG_STRIP_LVL > 10
/// Log at level 10
#define mul_dbg_10(__pLogMod, ...)  \
_mul_log_do((__pLogMod)->pDbgLogger, __pLogMod,  \
		(__pLogMod)->nDbgLvl, 10, __VA_ARGS__)
#else
#define mul_dbg_10(__pLogMod, ...) do{}while(0)
#endif

#else  // Non-debug

#define MUL_DBG_SHOULD(__pLogMod, __nLvl) 0

#define mul_dbg(...) do{}while(0)
#define mul_dbg_if(__condition, __pLogMod, __nLvl, ...) do{}while(0)
#define mul_dbg_v(__pLogMod, __nLvl, ...) do{}while(0)
#define mul_dbg_if_v(__condition, __pLogMod, __nLvl, ...) do{}while(0)
#define mul_dbg_buf(__pLogMod, __nLvl, __pBuf, __uLen, ...) do{}while(0)
#define mul_dbg_flush(__pLogMod) do{}while(0)

#define mul_dbg_0(__pLogMod, ...)  do{}while(0)
#define mul_dbg_1(__pLogMod, ...)  do{}while(0)
#define mul_dbg_2(__pLogMod, ...)  do{}while(0)
#define mul_dbg_3(__pLogMod, ...)  do{}while(0)
#define mul_dbg_4(__pLogMod, ...)  do{}while(0)
#define mul_dbg_5(__pLogMod, ...)  do{}while(0)
#define mul_dbg_6(__pLogMod, ...)  do{}while(0)
#define mul_dbg_7(__pLogMod, ...)  do{}while(0)
#define mul_dbg_8(__pLogMod, ...)  do{}while(0)
#define mul_dbg_9(__pLogMod, ...)  do{}while(0)
#define mul_dbg_10(__pLogMod, ...) do{}while(0)

#endif

/// Log at the lowest level so it is always logged
/// (unless log level is set to MUL_DONT_LOG).
#define mul_dbg_ALWAYS   mul_dbg_0
/// Log at level eLogLvlFatal
#define mul_dbg_FATAL    mul_dbg_0
/// Log at level eLogLvlAlert
#define mul_dbg_ALERT    mul_dbg_1
/// Log at level eLogLvlCritical
#define mul_dbg_CRITICAL mul_dbg_2
/// Log at level eLogLvlError
#define mul_dbg_ERROR    mul_dbg_3
/// Log at level eLogLvlWarning
#define mul_dbg_WARNING  mul_dbg_4
/// Log at level eLogLvlNotice
#define mul_dbg_NOTICE   mul_dbg_5
/// Log at level eLogLvlInfo
#define mul_dbg_INFO     mul_dbg_6
/// Log at level eLogLvlDbg
#define mul_dbg_DBG      mul_dbg_7
/// Log at level eLogLvlVerbose
#define mul_dbg_VERBOSE  mul_dbg_8
/// Log at level eLogLvlXtra1
#define mul_dbg_XTRA_1   mul_dbg_9
/// Log at level eLogLvlXtra2
#define mul_dbg_XTRA_2   mul_dbg_10
/// Log at level eLogLvlLowest
#define mul_dbg_LOWEST      mul_dbg_10

// } debug-log

// Log to default module {

#define MUL_LOG_SHOULD_(__nLvl) MUL_LOG_SHOULD(&_g_mulLogModDefault, __nLvl)
#define mul_log_(...)       mul_log(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_log_buf_(...)   mul_log_buf(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_log_flush_(...) mul_log_flush(&_g_mulLogModDefault, __VA_ARGS__)

#define mul_log_0_(...)  mul_log_0(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_log_1_(...)  mul_log_1(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_log_2_(...)  mul_log_2(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_log_3_(...)  mul_log_3(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_log_4_(...)  mul_log_4(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_log_5_(...)  mul_log_5(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_log_6_(...)  mul_log_6(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_log_7_(...)  mul_log_7(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_log_8_(...)  mul_log_8(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_log_9_(...)  mul_log_9(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_log_10_(...) mul_log_10(&_g_mulLogModDefault, __VA_ARGS__)

#define mul_log_ALWAYS_   mul_log_0_
#define mul_log_FATAL_    mul_log_0_
#define mul_log_ALERT_    mul_log_1_
#define mul_log_CRITICAL_ mul_log_2_
#define mul_log_ERROR_    mul_log_3_
#define mul_log_WARNING_  mul_log_4_
#define mul_log_NOTICE_   mul_log_5_
#define mul_log_INFO_     mul_log_6_
#define mul_log_DBG_      mul_log_7_
#define mul_log_VERBOSE_  mul_log_8_
#define mul_log_XTRA_1_   mul_log_9_
#define mul_log_XTRA_2_   mul_log_10_
#define mul_log_LOWEST_   mul_log_10_

#define MUL_DBG_SHOULD_(__nLvl) MUL_DBG_SHOULD(&_g_mulLogModDefault, __nLvl)
#define mul_dbg_(...)       mul_dbg(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_dbg_buf_(...)   mul_dbg_buf(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_dbg_flush_(...) mul_dbg_flush(&_g_mulLogModDefault, __VA_ARGS__)

#define mul_dbg_0_(...)  mul_dbg_0(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_dbg_1_(...)  mul_dbg_1(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_dbg_2_(...)  mul_dbg_2(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_dbg_3_(...)  mul_dbg_3(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_dbg_4_(...)  mul_dbg_4(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_dbg_5_(...)  mul_dbg_5(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_dbg_6_(...)  mul_dbg_6(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_dbg_7_(...)  mul_dbg_7(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_dbg_8_(...)  mul_dbg_8(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_dbg_9_(...)  mul_dbg_9(&_g_mulLogModDefault, __VA_ARGS__)
#define mul_dbg_10_(...) mul_dbg_10(&_g_mulLogModDefault, __VA_ARGS__)

#define mul_dbg_ALWAYS_   mul_dbg_0_
#define mul_dbg_FATAL_    mul_dbg_0_
#define mul_dbg_ALERT_    mul_dbg_1_
#define mul_dbg_CRITICAL_ mul_dbg_2_
#define mul_dbg_ERROR_    mul_dbg_3_
#define mul_dbg_WARNING_  mul_dbg_4_
#define mul_dbg_NOTICE_   mul_dbg_5_
#define mul_dbg_INFO_     mul_dbg_6_
#define mul_dbg_DBG_      mul_dbg_7_
#define mul_dbg_VERBOSE_  mul_dbg_8_
#define mul_dbg_XTRA_1_   mul_dbg_9_
#define mul_dbg_XTRA_2_   mul_dbg_10_
#define mul_dbg_LOWEST_   mul_dbg_10_

// } Log to default module

// } end of logging API

// Logger implementation {

/// A tag function that generates empty tags.
int mul_logtag_null(void *UNUSED_ARG(pCxt), mulLogModule_t *UNUSED_ARG(pLogMod),
		const mulLogAttr_t *UNUSED_ARG(pAttr),
		char *UNUSED_ARG(pTagBuf), int UNUSED_ARG(nBufSz));

/** A mulLogCxtFn_t function that generates empty tags and returns
  pLoggerCxt of pLogger.

@param pLogger: pointer to the logger.
@param pTagBuf: buffer to write the tag to, unused.
@param nBufSz: size of pTagBuf; unused.

@return pLoggerCxt from pLogMod
*/
void *mul_log_cxt_notag(mulLogger_t *pLogger,
		mulLogModule_t *UNUSED_ARG(pLogMod),
		const mulLogAttr_t *UNUSED_ARG(pAttr),
		char *UNUSED_ARG(pTagBuf), int UNUSED_ARG(nBufSz), int *tagLen);

/// A mulLogCxtFn_t function that calls tag_gen_fn to generate a tag and returns
/// pLoggerCxt of pLogger.
void *mul_log_cxt_gentag(mulLogger_t *pLogger, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz, int *tagLen);

/// A log-message function that doesn't print anything, type of
/// mulLogWriteMssgFn_t. Use this to completely ignore all logs.
void mul_log_write_mssg_null(void *UNUSED_ARG(p),
		const mulLogAttr_t *UNUSED_ARG(pAttr),
		const char *UNUSED_ARG(psTag), const char *UNUSED_ARG(fmt), ...)
		FORMAT_PRINTF(4, 5);

/// A dummy implementation of type of mulLogWritePartFn_t.
void mul_log_write_part_null(void *UNUSED_ARG(pCxt), const char *fmt, ...)
		FORMAT_PRINTF(2,3);

/// Buffer printf function that does not print anything;
/// type of mulBufPrintFn_t.
void mul_log_printf_buf_null(void *UNUSED_ARG(pCxt),
		mulLogPrintfFn_t *UNUSED_ARG(pf), const void *UNUSED_ARG(pBuf),
		unsigned int UNUSED_ARG(uLen));

/// A function that does nothing (with an unused pointer argument),
/// type of mulLogFlushFn_t & mulLogPostSeqFn_t.
void mul_log_xt_dummy(void *UNUSED_ARG(p));

#define MUL_LOGGER_SET_TAG_FN(__pLogger, __pTagCxt, __pTagFn)  \
	do {  \
		(__pLogger)->pTagCxt = __pTagCxt;  \
		(__pLogger)->tag_gen_fn = (mulLogTagFn_t*)(void*)(__pTagFn);  \
	} while (0)

// } Logger implementation

// global variables {

/// Returns the null log module which blackholes everything.
static inline const mulLogModule_t *MUL_LOG_MOD_NULL(void)
{ return &_g_mulLogModNull; }

/// Returns the default log module.
static inline mulLogModule_t *MUL_LOG_MOD(void)
{ return &_g_mulLogModDefault; }

/// Returns a null logger that doesn't actually log anything.
static inline const mulLogger_t *MUL_LOGGER_NULL(void)
{ return &_g_mulLoggerNull; }

/// Returns the default logger.
static inline mulLogger_t *MUL_LOGGER_DEFAULT(void)
{ return &_g_mulLoggerDefault; }

// } global variables

#ifdef __cplusplus
}  // extern "C"
#endif

#endif // MUL_BASE_LOG_H_

/*
Consider using X-macros to reduce the number of lines of macro definitions.

@code
// Step 1: Define the list
#define MUL_LOG_LEVEL_NAMES(X) \
    X(ALWAYS, 0) X(FATAL, 0) X(ALERT, 1) X(CRITICAL, 2) \
    X(ERROR, 3) X(WARNING, 4) X(NOTICE, 5) X(INFO, 6) \
    X(DBG, 7) X(VERBOSE, 8) X(XTRA_1, 9) X(XTRA_2, 10) X(LOWEST, 10)

// Step 2: Generate name aliases (this part works with X-macros)
#define X_LOG_ALIAS(name, num) \
    #define mul_log_##name  mul_log_##num

MUL_LOG_LEVEL_NAMES(X_LOG_ALIAS)
// Expands to:
//   #define mul_log_ALWAYS mul_log_0
//   #define mul_log_FATAL  mul_log_0
//   ... etc

// Step 3: Generate enum aliases
#define X_ENUM_ALIAS(name, num) \
    #define mul_log_eLogLvl##name mul_log_##name

MUL_LOG_LEVEL_NAMES(X_ENUM_ALIAS)

// Step 4: Generate default module variants
#define X_DEFAULT_MOD(name, num) \
    #define mul_log_##name##_(...) mul_log_##name(&_g_mulLogModDefault, __VA_ARGS__)

MUL_LOG_LEVEL_NAMES(X_DEFAULT_MOD)
@endcode
*/
