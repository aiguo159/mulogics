/**
@file to_syslog.h

@ingroup mulBase

*/

#ifndef MUL_BASE_LOG_TO_SYSLOG_H_
#define MUL_BASE_LOG_TO_SYSLOG_H_

#include <syslog.h>

#include "mul/base/defs.h"
#include "mul/base/dummy_fn.h"
#include "mul/base/log_common.h"
// #include "mul/base/usp_only.h"

#ifdef __cplusplus
extern "C" {
#endif

/// Log-message function using syslog.
/// @see mulLogWriteMssgFn_t
void mul_log_mssg_syslog(void *UNUSED_ARG(p), const mulLogAttr_t *pAttr,
		const char *psTag, const char *format, ...) FORMAT_PRINTF(4, 5);

/// Log-part function using syslog.
/// @see mulLogWritePartFn_t
void mul_log_part_syslog(void *UNUSED_ARG(p), const char *format, ...)
		FORMAT_PRINTF(2,3);

void mul_log_to_syslog_init(const char *psTag, int opt);

/// Set log functions for a printf-based logger.
#define MUL_LOGGER_SETUP_TO_SYSLOG(__logger)  \
do {  \
	(__logger)->pLoggerCxt = __logger;  \
	(__logger)->log_mssg_fn = mul_log_mssg_syslog;   \
	(__logger)->log_flush_fn = mul_dummy_1pvoid;  \
	(__logger)->log_seq_start_fn = mul_log_mssg_syslog;   \
	(__logger)->log_part_fn = mul_log_part_syslog;  \
	(__logger)->log_seq_done_fn = mul_dummy_1pvoid;  \
} while (0)

#define MUL_LOG_TO_SYSLOG_BUF_LEN 1024
#define MUL_LOG_TO_SYSLOG_MAX_TAG (MUL_LOG_TO_SYSLOG_BUF_LEN>>1)

#define MUL_SYSLOG_OPT_DEFAULT (LOG_NDELAY | LOG_PID)

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // MUL_BASE_LOG_TO_SYSLOG_H_
