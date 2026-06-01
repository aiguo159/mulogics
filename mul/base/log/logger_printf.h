/**
@file: logger_printf.h

Loggers that write logs to stdout using printf.

@ingroup mulLog

*/

#ifndef MUL_BASE_LOG_LOGGER_PRINTF_H_
#define MUL_BASE_LOG_LOGGER_PRINTF_H_

#include "mul/base/defs.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Log-message function using printf (or printk in Linux kernel).

Note: "\n" will be appended to the end of a log message.

@see mulLogWriteMssgFn_t
*/
void mul_log_mssg_printf(void *UNUSED_ARG(p),  const void *pAttr,
		const char *psTag, const char *format, ...) FORMAT_PRINTF(4, 5);

/// Log-flush function that flushes stdout.
/// @see mulLogFlushFn_t
void mul_log_flush_stdout(void *UNUSED_ARG(p));

/// Log-part function using printf (or printk in Linux kernel).
/// @see mulLogWritePartFn_t
void mul_log_part_printf(void *UNUSED_ARG(p), const char *format, ...)
		FORMAT_PRINTF(2,3);

/// Post long-sequence function.
/// @see mulLogPostSeqFn_t
void mul_log_seq_done_printf(void *UNUSED_ARG(pCtxt));

/// Set log functions for a printf-based logger.
#define MUL_LOGGER_SETUP_PRINTF(__logger)  \
do {  \
	(__logger)->pLoggerCxt = __logger;  \
	(__logger)->log_mssg_fn = (mulLogWriteMssgFn_t*)mul_log_mssg_printf;   \
	(__logger)->log_flush_fn = mul_log_flush_stdout;  \
	(__logger)->log_seq_start_fn = (mulLogWriteMssgFn_t*)mul_log_mssg_printf;  \
	(__logger)->log_part_fn = mul_log_part_printf;  \
	(__logger)->log_seq_done_fn = mul_log_seq_done_printf;  \
} while (0)

#ifdef __cplusplus
}
#endif

#endif  // MUL_BASE_LOG_LOGGER_PRINTF_H_
