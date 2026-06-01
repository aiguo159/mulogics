/**
@file logger_fprintf.h

@ingroup mulLog

Logger that writes log to a file. Logger context should be a file pointer.
*/

#ifndef MUL_BASE_LOG_LOGGER_FPRINTF_H_
#define MUL_BASE_LOG_LOGGER_FPRINTF_H_

#include "mul/base/defs.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Log-message function using fprintf.

Note: "\n" will be appended to the end of a log message.

@see mulLogWriteMssgFn_t
*/
void mul_log_mssg_fprintf(void *fp,  const void *pAttr,
		const char *psTag, const char *format, ...) FORMAT_PRINTF(4, 5);

/// Log-part function using fprintf.
/// @see mulLogWritePartFn_t
void mul_log_part_fprintf(void *fp, const char *format, ... )
		FORMAT_PRINTF(2, 3);

/// Post long-sequence function.
/// @see mulLogPostSeqFn_t
void mul_log_seq_done_fprintf(void *fp);

/// Log-flush function that flushes a file.
/// @see mulLogFlushFn_t
void mul_log_flush_file(void *fp);


/// Set log functions for a fprintf-based logger.
#define MUL_LOGGER_SETUP_FPRINTF(__logger, __filePtr)  \
do {  \
	(__logger)->pLoggerCxt = (void*)(__filePtr);  \
	(__logger)->log_mssg_fn = (mulLogWriteMssgFn_t*)mul_log_mssg_fprintf;   \
	(__logger)->log_flush_fn = mul_log_flush_file;  \
	(__logger)->log_seq_start_fn = (mulLogWriteMssgFn_t*)mul_log_mssg_fprintf; \
	(__logger)->log_part_fn = mul_log_part_fprintf;  \
	(__logger)->log_seq_done_fn = mul_log_seq_done_fprintf;  \
} while (0)


#ifdef __cplusplus
}
#endif

#endif  // MUL_BASE_LOG_LOGGER_FPRINTF_H_
