/**
@file async_fprintf_mb.c

Implementation of asynchronous logger with multi-buffer support.
*/

#include "mul/base/log/async_fprintf_mb.h"
#include "mul/base/log.h"

#include <stdarg.h>
#include <stddef.h>
#include <string.h>

/// Stack buffer size for vsnprintf in msgVprintf.
#define VPRINTF_STACK_BUF_SZ 4096

//------------------------------------------------------------------------------
// Internal helpers
//------------------------------------------------------------------------------

/// Allocate a new chunk.
static mulAsyncFprintfChunk_t *allocChunk(mulAsyncFprintfMbLogger_t *logger)
{
	size_t sz = sizeof(mulAsyncFprintfChunk_t) + logger->chunkSize;
	mulAsyncFprintfChunk_t *chunk =
		(mulAsyncFprintfChunk_t *)logger->pAllocator->fn_malloc(
			logger->pAllocator->pCtxt, sz);
	if (chunk) {
		list_init_head(&chunk->list);
		chunk->len = 0;
		chunk->capacity = logger->chunkSize;
		__atomic_fetch_add(&logger->chunkCount, 1, __ATOMIC_RELAXED);
	}
	return chunk;
}

/// Free a chunk.
static void freeChunk(mulAsyncFprintfMbLogger_t *logger,
		mulAsyncFprintfChunk_t *chunk)
{
	logger->pAllocator->fn_free(logger->pAllocator->pCtxt, chunk);
}

/// Allocate a new message with an initial chunk.
/// Returns NULL if either the message or initial chunk allocation fails.
static mulAsyncFprintfMsg_t *allocMsg(mulAsyncFprintfMbLogger_t *logger)
{
	mulAsyncFprintfMsg_t *msg =
		(mulAsyncFprintfMsg_t *)logger->pAllocator->fn_malloc(
			logger->pAllocator->pCtxt, sizeof(mulAsyncFprintfMsg_t));
	if (!msg) {
		return NULL;
	}

	msg->pLogger = logger;
	list_init_head(&msg->queueList);
	list_init_head(&msg->chunkList);
	msg->totalLen = 0;
	msg->chunkCount = 0;

	// Allocate initial chunk
	mulAsyncFprintfChunk_t *chunk = allocChunk(logger);
	if (!chunk) {
		logger->pAllocator->fn_free(logger->pAllocator->pCtxt, msg);
		return NULL;
	}
	list_insert_tail(&msg->chunkList, &chunk->list);
	msg->chunkCount = 1;

	return msg;
}

/// Free a message and all its chunks.
static void freeMsg(mulAsyncFprintfMbLogger_t *logger, mulAsyncFprintfMsg_t *msg)
{
	// Free all chunks
	LIST_FOR_EACH_SAFE(&msg->chunkList, pos) {
		list_remove(pos);
		mulAsyncFprintfChunk_t *chunk =
			CONTAINER_OF(pos, mulAsyncFprintfChunk_t, list);
		freeChunk(logger, chunk);
	}
	logger->pAllocator->fn_free(logger->pAllocator->pCtxt, msg);
}

/// Get the last (tail) chunk of a message.
static mulAsyncFprintfChunk_t *getLastChunk(mulAsyncFprintfMsg_t *msg)
{
	if (list_empty(&msg->chunkList)) {
		return NULL;
	}
	return CONTAINER_OF(msg->chunkList.pPrev, mulAsyncFprintfChunk_t, list);
}

/// Append data to message, allocating more chunks as needed.
/// Caches the current chunk pointer to avoid repeated getLastChunk() calls.
static int msgAppend(mulAsyncFprintfMbLogger_t *logger,
		mulAsyncFprintfMsg_t *msg, const char *data, int len)
{
	int written = 0;
	mulAsyncFprintfChunk_t *chunk = getLastChunk(msg);

	while (len > 0) {
		// Need a new chunk?
		if (!chunk || chunk->len >= chunk->capacity) {
			chunk = allocChunk(logger);
			if (!chunk) {
				break;  // Out of memory
			}
			list_insert_tail(&msg->chunkList, &chunk->list);
			msg->chunkCount++;
		}

		// Copy what fits into this chunk
		int space = chunk->capacity - chunk->len;
		int toCopy = (len < space) ? len : space;
		memcpy(chunk->data + chunk->len, data, (size_t)toCopy);
		chunk->len += toCopy;
		data += toCopy;
		len -= toCopy;
		written += toCopy;
	}

	msg->totalLen += written;
	return written;
}

/// Append formatted string to message using va_list.
/// Dynamically allocates for messages exceeding the stack buffer size.
static int msgVprintf(mulAsyncFprintfMbLogger_t *logger,
		mulAsyncFprintfMsg_t *msg, const char *format, va_list args)
{
	int needed = -1;

	// Try to format directly into last chunk if space available
	mulAsyncFprintfChunk_t *chunk = getLastChunk(msg);
	if (chunk && chunk->len < chunk->capacity) {
		int space = chunk->capacity - chunk->len;
		va_list args2;
		va_copy(args2, args);
		needed = vsnprintf(chunk->data + chunk->len, (size_t)space,
				format, args2);
		va_end(args2);

		if (needed >= 0 && needed < space) {
			// Fit in current chunk
			chunk->len += needed;
			msg->totalLen += needed;
			return needed;
		}
		// needed now contains total required length; fall through
	}

	// Format to stack buffer; allocate dynamically if too large
	char stackBuf[VPRINTF_STACK_BUF_SZ];
	char *buf = stackBuf;
	size_t bufSz = sizeof(stackBuf);
	char *dynBuf = NULL;

	if (needed >= (int)sizeof(stackBuf)) {
		// Message is larger than stack buffer - allocate dynamically
		bufSz = (size_t)needed + 1;
		dynBuf = (char *)logger->pAllocator->fn_malloc(
				logger->pAllocator->pCtxt, bufSz);
		if (dynBuf) {
			buf = dynBuf;
		}
		// else fall through to use stack buffer (truncated)
	}

	va_list args2;
	va_copy(args2, args);
	int n = vsnprintf(buf, bufSz, format, args2);
	va_end(args2);

	int result = 0;
	if (n > 0) {
		if (n >= (int)bufSz) {
			n = (int)bufSz - 1;
		}
		result = msgAppend(logger, msg, buf, n);
	}

	if (dynBuf) {
		logger->pAllocator->fn_free(logger->pAllocator->pCtxt, dynBuf);
	}

	return result;
}

/// Enqueue a message (takes queue lock).
/// Discards the message if logger has been stopped.
static void enqueueMsg(mulAsyncFprintfMbLogger_t *logger,
		mulAsyncFprintfMsg_t *msg)
{
	pthread_mutex_lock(&logger->queueMtx);
	if (logger->stopFlag) {
		pthread_mutex_unlock(&logger->queueMtx);
		freeMsg(logger, msg);
		return;
	}
	list_insert_tail(&logger->msgQueue, &msg->queueList);
	logger->queueLen++;
	__atomic_fetch_add(&logger->enqueueCount, 1, __ATOMIC_RELAXED);
	pthread_cond_signal(&logger->cvNotEmpty);
	pthread_mutex_unlock(&logger->queueMtx);
}

/// Write all chunks of a message to file.
static void writeMsg(mulAsyncFprintfMbLogger_t *logger, mulAsyncFprintfMsg_t *msg)
{
	LIST_FOR_EACH(&msg->chunkList, pos) {
		mulAsyncFprintfChunk_t *chunk =
			CONTAINER_OF(pos, mulAsyncFprintfChunk_t, list);
		if (chunk->len > 0) {
			fwrite(chunk->data, 1, (size_t)chunk->len, logger->fp);
		}
	}
}

/// Background writer thread function.
/// Uses batch dequeue to reduce lock contention.
static void *writerThreadFn(void *arg)
{
	mulAsyncFprintfMbLogger_t *logger = (mulAsyncFprintfMbLogger_t *)arg;

	while (1) {
		pthread_mutex_lock(&logger->queueMtx);

		// Wait for work or stop signal
		while (list_empty(&logger->msgQueue) && !logger->stopFlag) {
			pthread_cond_wait(&logger->cvNotEmpty, &logger->queueMtx);
		}

		// Check for stop with empty queue
		if (list_empty(&logger->msgQueue) && logger->stopFlag) {
			pthread_mutex_unlock(&logger->queueMtx);
			break;
		}

		// Batch dequeue: splice entire queue into local list
		DECL_LIST_HEAD(localQueue);
		list_splice_tail(&localQueue, &logger->msgQueue);
		int batchLen = logger->queueLen;
		logger->queueLen = 0;
		logger->writerBusy = true;
		pthread_mutex_unlock(&logger->queueMtx);

		// Write all messages (outside lock)
		LIST_FOR_EACH_SAFE(&localQueue, pos) {
			list_remove(pos);
			mulAsyncFprintfMsg_t *msg =
				CONTAINER_OF(pos, mulAsyncFprintfMsg_t, queueList);
			writeMsg(logger, msg);
			freeMsg(logger, msg);
		}
		__atomic_fetch_add(&logger->writeCount, batchLen, __ATOMIC_RELAXED);

		// Signal flush waiters
		pthread_mutex_lock(&logger->queueMtx);
		logger->writerBusy = false;
		pthread_cond_broadcast(&logger->cvDrained);
		pthread_mutex_unlock(&logger->queueMtx);
	}

	return NULL;
}

//------------------------------------------------------------------------------
// Public API
//------------------------------------------------------------------------------

int mul_async_fprintf_mb_init(mulAsyncFprintfMbLogger_t *logger, FILE *fp,
		mulMemAllocator_t *allocator, int chunkSize)
{
	if (!logger || !fp || !allocator) {
		return -1;
	}

	memset(logger, 0, sizeof(*logger));
	logger->fp = fp;
	logger->pAllocator = allocator;
	if (chunkSize <= 0) {
		chunkSize = MUL_ASYNC_FPRINTF_MB_DEFAULT_CHUNK_SZ;
	} else if (chunkSize < MUL_ASYNC_FPRINTF_MB_MIN_CHUNK_SZ) {
		chunkSize = MUL_ASYNC_FPRINTF_MB_MIN_CHUNK_SZ;
	}
	logger->chunkSize = chunkSize;

	list_init_head(&logger->msgQueue);

	if (pthread_mutex_init(&logger->queueMtx, NULL) != 0) {
		return -2;
	}
	if (pthread_cond_init(&logger->cvNotEmpty, NULL) != 0) {
		pthread_mutex_destroy(&logger->queueMtx);
		return -3;
	}
	if (pthread_cond_init(&logger->cvDrained, NULL) != 0) {
		pthread_cond_destroy(&logger->cvNotEmpty);
		pthread_mutex_destroy(&logger->queueMtx);
		return -4;
	}

	return 0;
}

int mul_async_fprintf_mb_start(mulAsyncFprintfMbLogger_t *logger)
{
	if (!logger || logger->threadStarted) {
		return -1;
	}

	int rc = pthread_create(&logger->writerThread, NULL, writerThreadFn, logger);
	if (rc != 0) {
		return -2;
	}

	logger->threadStarted = true;
	return 0;
}

void mul_async_fprintf_mb_stop(mulAsyncFprintfMbLogger_t *logger)
{
	if (!logger || !logger->threadStarted) {
		return;
	}

	// Signal stop
	pthread_mutex_lock(&logger->queueMtx);
	logger->stopFlag = true;
	pthread_cond_signal(&logger->cvNotEmpty);
	pthread_mutex_unlock(&logger->queueMtx);

	// Wait for thread
	pthread_join(logger->writerThread, NULL);
	logger->threadStarted = false;

	// Flush any remaining messages in queue
	while (!list_empty(&logger->msgQueue)) {
		listHead_t *head = logger->msgQueue.pNext;
		list_remove(head);
		mulAsyncFprintfMsg_t *msg =
			CONTAINER_OF(head, mulAsyncFprintfMsg_t, queueList);
		writeMsg(logger, msg);
		freeMsg(logger, msg);
	}
	fflush(logger->fp);

	// Clean up synchronization primitives
	pthread_cond_destroy(&logger->cvDrained);
	pthread_cond_destroy(&logger->cvNotEmpty);
	pthread_mutex_destroy(&logger->queueMtx);
}

void mul_async_fprintf_mb_flush(void *pCxt)
{
	mulAsyncFprintfMbLogger_t *logger = (mulAsyncFprintfMbLogger_t *)pCxt;
	if (!logger) {
		return;
	}

	pthread_mutex_lock(&logger->queueMtx);
	while (!list_empty(&logger->msgQueue) || logger->writerBusy) {
		pthread_cond_wait(&logger->cvDrained, &logger->queueMtx);
	}
	pthread_mutex_unlock(&logger->queueMtx);

	fflush(logger->fp);
}

void mul_async_fprintf_mb_stats(mulAsyncFprintfMbLogger_t *logger,
		unsigned long long *enqueued, unsigned long long *written,
		unsigned long long *chunks, int *pending)
{
	if (!logger) {
		return;
	}

	if (enqueued) {
		*enqueued = __atomic_load_n(&logger->enqueueCount, __ATOMIC_RELAXED);
	}
	if (written) {
		*written = __atomic_load_n(&logger->writeCount, __ATOMIC_RELAXED);
	}
	if (chunks) {
		*chunks = __atomic_load_n(&logger->chunkCount, __ATOMIC_RELAXED);
	}
	if (pending) {
		pthread_mutex_lock(&logger->queueMtx);
		*pending = logger->queueLen;
		pthread_mutex_unlock(&logger->queueMtx);
	}
}

//------------------------------------------------------------------------------
// mulLogger_t callback functions
//------------------------------------------------------------------------------

void *mul_async_fprintf_mb_get_cxt(struct _mulLogger *pLogger,
		struct _mulLogModule *pMod, const mulLogAttr_t *pAttr,
		char *pTagBuf, int nBufSz, int *tagLen)
{
	mulLogger_t *lgr = (mulLogger_t *)pLogger;
	mulAsyncFprintfMbLogger_t *asyncLgr =
		(mulAsyncFprintfMbLogger_t *)lgr->pLoggerCxt;

	// Allocate message for this log operation
	mulAsyncFprintfMsg_t *msg = allocMsg(asyncLgr);
	if (!msg) {
		*tagLen = 0;
		return NULL;
	}

	// Generate tag if tag function is set
	if (lgr->tag_gen_fn) {
		*tagLen = lgr->tag_gen_fn(lgr->pTagCxt, (mulLogModule_t *)pMod,
				(const mulLogAttr_t *)pAttr, pTagBuf, nBufSz);
		if (*tagLen < 0) {
			// Tag function says skip this message
			freeMsg(asyncLgr, msg);
			return NULL;
		}
	} else {
		*tagLen = 0;
	}

	return msg;
}

void mul_async_fprintf_mb_log(void *pCxt, const mulLogAttr_t *pAttr,
		const char *psTag, const char *format, ...)
{
	(void)pAttr;
	mulAsyncFprintfMsg_t *msg = (mulAsyncFprintfMsg_t *)pCxt;
	if (!msg) {
		return;
	}

	mulAsyncFprintfMbLogger_t *logger = msg->pLogger;

	// Write tag if provided
	if (psTag && psTag[0]) {
		msgAppend(logger, msg, psTag, (int)strlen(psTag));
	}

	// Format and append message
	va_list args;
	va_start(args, format);
	msgVprintf(logger, msg, format, args);
	va_end(args);

	// Add newline
	msgAppend(logger, msg, "\n", 1);

	// Queue the message
	enqueueMsg(logger, msg);
}

void mul_async_fprintf_mb_seq_start(void *pCxt, const mulLogAttr_t *pAttr,
		const char *psTag, const char *format, ...)
{
	(void)pAttr;
	mulAsyncFprintfMsg_t *msg = (mulAsyncFprintfMsg_t *)pCxt;
	if (!msg) {
		return;
	}

	mulAsyncFprintfMbLogger_t *logger = msg->pLogger;

	// Write tag if provided
	if (psTag && psTag[0]) {
		msgAppend(logger, msg, psTag, (int)strlen(psTag));
	}

	// Format and append first part
	va_list args;
	va_start(args, format);
	msgVprintf(logger, msg, format, args);
	va_end(args);
}

void mul_async_fprintf_mb_part(void *pCxt, const char *format, ...)
{
	mulAsyncFprintfMsg_t *msg = (mulAsyncFprintfMsg_t *)pCxt;
	if (!msg) {
		return;
	}

	mulAsyncFprintfMbLogger_t *logger = msg->pLogger;

	va_list args;
	va_start(args, format);
	msgVprintf(logger, msg, format, args);
	va_end(args);
}

void mul_async_fprintf_mb_seq_done(void *pCxt)
{
	mulAsyncFprintfMsg_t *msg = (mulAsyncFprintfMsg_t *)pCxt;
	if (!msg) {
		return;
	}

	mulAsyncFprintfMbLogger_t *logger = msg->pLogger;

	// Add newline
	msgAppend(logger, msg, "\n", 1);

	// Queue the message
	enqueueMsg(logger, msg);
}
