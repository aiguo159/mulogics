/**
@file async_fprintf.h

@ingroup mulLog

Asynchronous logger that writes to a file using a background thread.
Uses a fixed-size buffer pool with doubly-linked list for message queuing.

Features:
- Background thread handles all file I/O
- Lock-free logging: get_cxt_fn allocates a buffer per log call
- Configurable buffer size for log messages
- Uses mulMemAllocator_t for memory allocation (must be thread-safe)
- Messages from different threads are ordered by queue order (FIFO)

Note: Messages that exceed the buffer size will be truncated.
For multi-buffer support (no truncation), use async_fprintf_mb.h instead.

Threading model:
- get_cxt_fn allocates a buffer per log call, returns buffer pointer
- log_mssg_fn formats to buffer and queues immediately
- log_seq_start_fn/log_part_fn write to buffer (no lock needed)
- log_seq_done_fn queues buffer (takes queue mutex briefly)
- Background thread dequeues and writes

No logger mutex needed - each log operation gets its own buffer.
*/

#ifndef MUL_BASE_LOG_ASYNC_FPRINTF_H_
#define MUL_BASE_LOG_ASYNC_FPRINTF_H_

#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>

#include "mul/base/defs.h"
#include "mul/base/list.h"
#include "mul/base/log_common.h"
#include "mul/base/malloc_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/// Default buffer size for a single log message.
#define MUL_ASYNC_FPRINTF_DEFAULT_BUF_SZ 1024

/// Minimum buffer size enforced by init.
#define MUL_ASYNC_FPRINTF_MIN_BUF_SZ 64

struct mulAsyncFprintfLogger;

/// A single log message buffer (context returned by get_cxt_fn).
typedef struct mulAsyncFprintfBuf {
	struct mulAsyncFprintfLogger *pLogger; ///< Back-pointer to logger.
	listHead_t list;    ///< List linkage for queuing.
	int len;            ///< Length of message in buffer.
	int capacity;       ///< Total capacity of data buffer.
	char data[];        ///< Flexible array member for message content.
} mulAsyncFprintfBuf_t;

/// Asynchronous fprintf logger context.
typedef struct mulAsyncFprintfLogger {
	FILE *fp;                       ///< File to write to.
	mulMemAllocator_t *pAllocator;  ///< Memory allocator for buffers.
	int bufSize;                    ///< Size of each message buffer.

	// Thread synchronization
	pthread_t writerThread;         ///< Background writer thread.
	pthread_mutex_t queueMtx;       ///< Mutex for queue access.
	pthread_cond_t cvNotEmpty;      ///< Condition: queue not empty.
	pthread_cond_t cvDrained;       ///< Condition: queue drained.
	bool stopFlag;                  ///< Signal to stop writer thread.
	bool threadStarted;             ///< Whether thread has been started.
	bool writerBusy;                ///< Writer thread is processing a batch.

	// Message queue (protected by queueMtx)
	listHead_t msgQueue;            ///< Queue of pending messages.
	int queueLen;                   ///< Number of messages in queue.

	// Statistics (access via __atomic builtins only)
	unsigned long long enqueueCount;  ///< Total messages enqueued.
	unsigned long long writeCount;    ///< Total messages written.
	unsigned long long truncCount;    ///< Messages truncated due to size.
} mulAsyncFprintfLogger_t;

/// Initialize an async fprintf logger.
/// @param logger The logger context to initialize.
/// @param fp File pointer to write to (e.g., from fopen).
/// @param allocator Memory allocator for message buffers (must be thread-safe).
/// @param bufSize Size of each message buffer (0 for default).
/// @return 0 on success, negative on error.
int mul_async_fprintf_init(mulAsyncFprintfLogger_t *logger, FILE *fp,
		mulMemAllocator_t *allocator, int bufSize);

/// Start the background writer thread.
/// @param logger The logger context.
/// @return 0 on success, negative on error.
int mul_async_fprintf_start(mulAsyncFprintfLogger_t *logger);

/// Stop the background writer thread and clean up.
/// Waits for all queued messages to be written before returning.
/// @param logger The logger context.
void mul_async_fprintf_stop(mulAsyncFprintfLogger_t *logger);

/// Flush pending messages (blocks until queue is empty).
/// @param pCxt The logger context (for mulLogFlushFn_t compatibility).
void mul_async_fprintf_flush(void *pCxt);

/// Get queue statistics.
/// @param logger The logger context.
/// @param enqueued Output: total messages enqueued.
/// @param written Output: total messages written.
/// @param truncated Output: messages truncated due to size.
/// @param pending Output: messages currently in queue.
void mul_async_fprintf_stats(mulAsyncFprintfLogger_t *logger,
		unsigned long long *enqueued, unsigned long long *written,
		unsigned long long *truncated, int *pending);

//------------------------------------------------------------------------------
// Functions to be used as mulLogger_t callbacks
//------------------------------------------------------------------------------

struct _mulLogger;
struct _mulLogModule;

/// Get context function - allocates a buffer, optionally generates tag.
/// Implements mulLogCtxFn_t. Returns pointer to buffer, or NULL on failure.
/// @param pLogger The mulLogger_t (pLoggerCxt points to mulAsyncFprintfLogger_t)
/// @param pMod Log module (passed to tag_gen_fn if set).
/// @param pAttr Log attributes (passed to tag_gen_fn if set).
/// @param pTagBuf Buffer to write tag to.
/// @param nBufSz Size of tag buffer.
/// @param tagLen Output: length of tag written (0 if no tag).
/// @return Pointer to allocated mulAsyncFprintfBuf_t, or NULL.
void *mul_async_fprintf_get_cxt(struct _mulLogger *pLogger,
		struct _mulLogModule *pMod, const mulLogAttr_t *pAttr,
		char *pTagBuf, int nBufSz, int *tagLen);

/// Log a complete message - formats to buffer and queues.
/// Implements mulLogWriteMssgFn_t. pCxt is mulAsyncFprintfBuf_t*.
void mul_async_fprintf_log(void *pCxt, const mulLogAttr_t *pAttr,
		const char *psTag, const char *format, ...) FORMAT_PRINTF(4, 5);

/// Start a multi-part log sequence - formats first part to buffer.
/// Implements mulLogWriteMssgFn_t. pCxt is mulAsyncFprintfBuf_t*.
void mul_async_fprintf_seq_start(void *pCxt, const mulLogAttr_t *pAttr,
		const char *psTag, const char *format, ...) FORMAT_PRINTF(4, 5);

/// Append to a multi-part log sequence.
/// Implements mulLogWritePartFn_t. pCxt is mulAsyncFprintfBuf_t*.
void mul_async_fprintf_part(void *pCxt,
		const char *format, ...) FORMAT_PRINTF(2, 3);

/// End a multi-part log sequence - adds newline and queues buffer.
/// Implements mulLogPostSeqFn_t. pCxt is mulAsyncFprintfBuf_t*.
void mul_async_fprintf_seq_done(void *pCxt);


#ifdef __cplusplus
}
#endif

#endif  // MUL_BASE_LOG_ASYNC_FPRINTF_H_
