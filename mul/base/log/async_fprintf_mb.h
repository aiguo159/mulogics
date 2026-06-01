/**
@file async_fprintf_mb.h

@ingroup mulLog

Asynchronous logger with multi-buffer support for messages that exceed
a single buffer size. Unlike async_fprintf.h which truncates long messages,
this implementation chains multiple buffers together to handle arbitrarily
long messages.

Features:
- All features of async_fprintf.h
- Supports chained buffers for long messages (no truncation)
- Each message can span multiple buffer chunks
- Memory efficient: only allocates as many chunks as needed

Threading model (same as async_fprintf.h):
- get_cxt_fn allocates a message, returns pointer to it
- log_mssg_fn formats and queues immediately
- log_seq_start_fn/log_part_fn append to message, allocate more chunks as needed
- log_seq_done_fn queues message

No logger mutex needed - each log operation gets its own message.
*/

#ifndef MUL_BASE_LOG_ASYNC_FPRINTF_MB_H_
#define MUL_BASE_LOG_ASYNC_FPRINTF_MB_H_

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

/// Default chunk size for message buffers.
#define MUL_ASYNC_FPRINTF_MB_DEFAULT_CHUNK_SZ 512

/// Minimum chunk size enforced by init.
#define MUL_ASYNC_FPRINTF_MB_MIN_CHUNK_SZ 32

struct mulAsyncFprintfMbLogger;

/// A single buffer chunk (part of a potentially larger message).
typedef struct mulAsyncFprintfChunk {
	listHead_t list;    ///< List linkage for chaining chunks.
	int len;            ///< Length of data in this chunk.
	int capacity;       ///< Capacity of this chunk.
	char data[];        ///< Flexible array member for chunk content.
} mulAsyncFprintfChunk_t;

/// A complete message composed of one or more chunks (context returned by get_cxt_fn).
typedef struct mulAsyncFprintfMsg {
	struct mulAsyncFprintfMbLogger *pLogger; ///< Back-pointer to logger.
	listHead_t queueList;   ///< List linkage for message queue.
	listHead_t chunkList;   ///< Head of chunk list for this message.
	int totalLen;           ///< Total length across all chunks.
	int chunkCount;         ///< Number of chunks in this message.
} mulAsyncFprintfMsg_t;

/// Asynchronous fprintf logger with multi-buffer support.
typedef struct mulAsyncFprintfMbLogger {
	FILE *fp;                       ///< File to write to.
	mulMemAllocator_t *pAllocator;  ///< Memory allocator for buffers.
	int chunkSize;                  ///< Size of each buffer chunk.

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
	unsigned long long chunkCount;    ///< Total chunks allocated.
} mulAsyncFprintfMbLogger_t;

/// Initialize an async fprintf multi-buffer logger.
/// @param logger The logger context to initialize.
/// @param fp File pointer to write to (e.g., from fopen).
/// @param allocator Memory allocator for message buffers (must be thread-safe).
/// @param chunkSize Size of each buffer chunk (0 for default).
/// @return 0 on success, negative on error.
int mul_async_fprintf_mb_init(mulAsyncFprintfMbLogger_t *logger, FILE *fp,
		mulMemAllocator_t *allocator, int chunkSize);

/// Start the background writer thread.
/// @param logger The logger context.
/// @return 0 on success, negative on error.
int mul_async_fprintf_mb_start(mulAsyncFprintfMbLogger_t *logger);

/// Stop the background writer thread and clean up.
/// Waits for all queued messages to be written before returning.
/// @param logger The logger context.
void mul_async_fprintf_mb_stop(mulAsyncFprintfMbLogger_t *logger);

/// Flush pending messages (blocks until queue is empty).
/// @param pCxt The logger context (for mulLogFlushFn_t compatibility).
void mul_async_fprintf_mb_flush(void *pCxt);

/// Get queue statistics.
/// @param logger The logger context.
/// @param enqueued Output: total messages enqueued.
/// @param written Output: total messages written.
/// @param chunks Output: total chunks allocated.
/// @param pending Output: messages currently in queue.
void mul_async_fprintf_mb_stats(mulAsyncFprintfMbLogger_t *logger,
		unsigned long long *enqueued, unsigned long long *written,
		unsigned long long *chunks, int *pending);

//------------------------------------------------------------------------------
// Functions to be used as mulLogger_t callbacks
//------------------------------------------------------------------------------

struct _mulLogger;
struct _mulLogModule;

/// Get context function - allocates a message, optionally generates tag.
/// Implements mulLogCtxFn_t. Returns pointer to message, or NULL on failure.
void *mul_async_fprintf_mb_get_cxt(struct _mulLogger *pLogger,
		struct _mulLogModule *pMod, const mulLogAttr_t *pAttr,
		char *pTagBuf, int nBufSz, int *tagLen);

/// Log a complete message - formats and queues.
/// Implements mulLogWriteMssgFn_t. pCxt is mulAsyncFprintfMsg_t*.
void mul_async_fprintf_mb_log(void *pCxt, const mulLogAttr_t *pAttr,
		const char *psTag, const char *format, ...) FORMAT_PRINTF(4, 5);

/// Start a multi-part log sequence - formats first part.
/// Implements mulLogWriteMssgFn_t. pCxt is mulAsyncFprintfMsg_t*.
void mul_async_fprintf_mb_seq_start(void *pCxt, const mulLogAttr_t *pAttr,
		const char *psTag, const char *format, ...) FORMAT_PRINTF(4, 5);

/// Append to a multi-part log sequence.
/// Implements mulLogWritePartFn_t. pCxt is mulAsyncFprintfMsg_t*.
void mul_async_fprintf_mb_part(void *pCxt,
		const char *format, ...) FORMAT_PRINTF(2, 3);

/// End a multi-part log sequence - adds newline and queues.
/// Implements mulLogPostSeqFn_t. pCxt is mulAsyncFprintfMsg_t*.
void mul_async_fprintf_mb_seq_done(void *pCxt);


#ifdef __cplusplus
}
#endif

#endif  // MUL_BASE_LOG_ASYNC_FPRINTF_MB_H_
