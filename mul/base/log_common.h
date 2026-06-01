/**
@defgroup mulLog Mul logging
@ingroup mulBase
*/

/**
@file log_common.h

Common to both C-logging and C++-logging: log severity level definitions,
fail-safe error writer.

@ingroup mulLog

*/

#ifndef MUL_BASE_LOG_COMMON_H_
#define MUL_BASE_LOG_COMMON_H_

#include "mul/base/defs.h"

/// Type of function that writes (or handles) a buffer of a given size.
typedef void (mulBufWriteFn_t)(void *pCxt, const char *pBuf, int bufSz);

#ifndef _MUL_LOG_FAILSAFE_BUF_SZ
#define _MUL_LOG_FAILSAFE_BUF_SZ 992
#endif

#ifdef __cplusplus
extern "C" {
#endif

/// Set buf-writer function (and its context) for the logging framework to
/// output errors produced by itself.
///@param pCxt: pointer to the context of writer function.
///@param pf: writer function to output the error message.
int mul_log_set_failsafe_writer(void *pCxt, mulBufWriteFn_t *pf);

// private, don't use {
extern void *_mulLogFailSafeWriteCxt;
extern mulBufWriteFn_t *_mul_log_failsafe_write_fn;
// }

void mul_log_write_buf_stderr(void *pCxt, const char *pBuf, int bufSz);

#ifdef __cplusplus
}  // extern "C"
#endif

#define _MUL_BASE_LOG_LVL_DEFINED_ 1

/// Set log severity level to this to ignore all logging.
#define MUL_DONT_LOG (-1)

/// Definition of log severity levels; same set of levels as syslog with
/// 3 additional levels (VERBOSE ...).
typedef enum {
	eLogLvlAlways = 0,
	eLogLvlFatal = 0,// emergency, fatal
	eLogLvlAlert,
	eLogLvlCritical,
	eLogLvlError,
	eLogLvlWarning,
	eLogLvlNotice,
	eLogLvlInfo,
	eLogLvlDbg,
	eLogLvlVerbose,
	eLogLvlXtra1,
	eLogLvlXtra2,  // 10
	eLogLvlLowest = eLogLvlXtra2  // 10
} mulLogLvl_t;

#ifdef __cplusplus
namespace mul {
typedef struct LogAttr {
#else
typedef struct _mulLogAttr {
#endif
	const char *psFile_;
	const char *psFn_;
	int nLine_;
	// log severity level.
	int nLvl_;

#ifdef __cplusplus
	LogAttr(const char *psFile, const char *psFn, int line, int lvl)
		: psFile_(psFile), psFn_(psFn), nLine_(line), nLvl_(lvl)
	{}
#endif

} mulLogAttr_t;

#ifdef __cplusplus
}  // namespace mul

using mulLogAttr_t = mul::LogAttr;

#endif


// Logging internal use.
// Use snprintf to write to a buffer first; will not output log on 0-write or
// error.
#define _MUL_LOG_FAILSAFE_WRITE_ERR(fmt, ...)  \
do {  \
	char buf[_MUL_LOG_FAILSAFE_BUF_SZ];  \
	int n = snprintf(buf, _MUL_LOG_FAILSAFE_BUF_SZ, fmt, ##__VA_ARGS__);  \
	if (n > 0) {  \
		if (n >= _MUL_LOG_FAILSAFE_BUF_SZ) {  \
			n = _MUL_LOG_FAILSAFE_BUF_SZ - 1;  \
		}  \
		_mul_log_failsafe_write_fn(_mulLogFailSafeWriteCxt, buf, n);  \
	}  \
} while (0)

#endif  // MUL_BASE_LOG_COMMON_H_
