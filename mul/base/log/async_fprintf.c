/**
@file async_fprintf.c

Implementation of asynchronous fprintf logger.
*/

#include "mul/base/log/async_fprintf.h"
#include "mul/base/log.h"

#include <stdarg.h>
#include <stddef.h>
#include <string.h>

//------------------------------------------------------------------------------
// Internal helpers
//------------------------------------------------------------------------------

/// Allocate a new buffer.
static mulAsyncFprintfBuf_t *allocBuf(mulAsyncFprintfLogger_t *logger)
{
	size_t sz = sizeof(mulAsyncFprintfBuf_t) + logger->bufSize;
	mulAsyncFprintfBuf_t *buf =
		(mulAsyncFprintfBuf_t *)logger->pAllocator->fn_malloc(
			logger->pAllocator->pCtxt, sz);
	if (buf) {
		buf->pLogger = logger;
		list_init_head(&buf->list);
		buf->len = 0;
		buf->capacity = logger->bufSize;
	}
	return buf;
}

/// Free a buffer.
static void freeBuf(mulAsyncFprintfLogger_t *logger, mulAsyncFprintfBuf_t *buf)
{
	logger->pAllocator->fn_free(logger->pAllocator->pCtxt, buf);
}

/// Enqueue a buffer (takes queue lock).
/// Discards the buffer if logger has been stopped.
static void enqueueBuf(mulAsyncFprintfLogger_t *logger,
		mulAsyncFprintfBuf_t *buf)
{
	pthread_mutex_lock(&logger->queueMtx);
	if (logger->stopFlag) {
		pthread_mutex_unlock(&logger->queueMtx);
		freeBuf(logger, buf);
		return;
	}
	list_insert_tail(&logger->msgQueue, &buf->list);
	logger->queueLen++;
	__atomic_fetch_add(&logger->enqueueCount, 1, __ATOMIC_RELAXED);
	pthread_cond_signal(&logger->cvNotEmpty);
	pthread_mutex_unlock(&logger->queueMtx);
}

/// Background writer thread function.
/// Uses batch dequeue to reduce lock contention.
static void *writerThreadFn(void *arg)
{
	mulAsyncFprintfLogger_t *logger = (mulAsyncFprintfLogger_t *)arg;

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
			mulAsyncFprintfBuf_t *buf =
				CONTAINER_OF(pos, mulAsyncFprintfBuf_t, list);
			if (buf->len > 0) {
				fwrite(buf->data, 1, (size_t)buf->len, logger->fp);
			}
			freeBuf(logger, buf);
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

int mul_async_fprintf_init(mulAsyncFprintfLogger_t *logger, FILE *fp,
		mulMemAllocator_t *allocator, int bufSize)
{
	if (!logger || !fp || !allocator) {
		return -1;
	}

	memset(logger, 0, sizeof(*logger));
	logger->fp = fp;
	logger->pAllocator = allocator;
	if (bufSize <= 0) {
		bufSize = MUL_ASYNC_FPRINTF_DEFAULT_BUF_SZ;
	} else if (bufSize < MUL_ASYNC_FPRINTF_MIN_BUF_SZ) {
		bufSize = MUL_ASYNC_FPRINTF_MIN_BUF_SZ;
	}
	logger->bufSize = bufSize;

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

int mul_async_fprintf_start(mulAsyncFprintfLogger_t *logger)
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

void mul_async_fprintf_stop(mulAsyncFprintfLogger_t *logger)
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
		mulAsyncFprintfBuf_t *buf =
			CONTAINER_OF(head, mulAsyncFprintfBuf_t, list);
		if (buf->len > 0) {
			fwrite(buf->data, 1, (size_t)buf->len, logger->fp);
		}
		freeBuf(logger, buf);
	}
	fflush(logger->fp);

	// Clean up synchronization primitives
	pthread_cond_destroy(&logger->cvDrained);
	pthread_cond_destroy(&logger->cvNotEmpty);
	pthread_mutex_destroy(&logger->queueMtx);
}

void mul_async_fprintf_flush(void *pCxt)
{
	mulAsyncFprintfLogger_t *logger = (mulAsyncFprintfLogger_t *)pCxt;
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

void mul_async_fprintf_stats(mulAsyncFprintfLogger_t *logger,
		unsigned long long *enqueued, unsigned long long *written,
		unsigned long long *truncated, int *pending)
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
	if (truncated) {
		*truncated = __atomic_load_n(&logger->truncCount, __ATOMIC_RELAXED);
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

void *mul_async_fprintf_get_cxt(struct _mulLogger *pLogger,
		struct _mulLogModule *pMod, const mulLogAttr_t *pAttr,
		char *pTagBuf, int nBufSz, int *tagLen)
{
	mulLogger_t *lgr = (mulLogger_t *)pLogger;
	mulAsyncFprintfLogger_t *asyncLgr =
		(mulAsyncFprintfLogger_t *)lgr->pLoggerCxt;

	// Allocate buffer for this log message
	mulAsyncFprintfBuf_t *buf = allocBuf(asyncLgr);
	if (!buf) {
		*tagLen = 0;
		return NULL;
	}

	// Generate tag if tag function is set
	if (lgr->tag_gen_fn) {
		*tagLen = lgr->tag_gen_fn(lgr->pTagCxt, (mulLogModule_t *)pMod,
				(const mulLogAttr_t *)pAttr, pTagBuf, nBufSz);
		if (*tagLen < 0) {
			// Tag function says skip this message
			freeBuf(asyncLgr, buf);
			return NULL;
		}
	} else {
		*tagLen = 0;
	}

	return buf;
}

void mul_async_fprintf_log(void *pCxt, const mulLogAttr_t *pAttr,
		const char *psTag, const char *format, ...)
{
	(void)pAttr;
	mulAsyncFprintfBuf_t *buf = (mulAsyncFprintfBuf_t *)pCxt;
	if (!buf) {
		return;
	}

	mulAsyncFprintfLogger_t *logger = buf->pLogger;

	// Write tag if provided
	if (psTag && psTag[0]) {
		int tagLen = (int)strlen(psTag);
		if (tagLen < buf->capacity - buf->len) {
			memcpy(buf->data + buf->len, psTag, (size_t)tagLen);
			buf->len += tagLen;
		}
	}

	// Format message
	va_list args;
	va_start(args, format);
	int space = buf->capacity - buf->len - 1;  // -1 for newline
	if (space > 0) {
		int n = vsnprintf(buf->data + buf->len, (size_t)space, format, args);
		if (n > 0) {
			if (n >= space) {
				buf->len = buf->capacity - 1;  // Truncated
				__atomic_fetch_add(&logger->truncCount, 1, __ATOMIC_RELAXED);
			} else {
				buf->len += n;
			}
		}
	}
	va_end(args);

	// Add newline
	if (buf->len < buf->capacity) {
		buf->data[buf->len++] = '\n';
	}

	// Queue the message
	enqueueBuf(logger, buf);
}

void mul_async_fprintf_seq_start(void *pCxt, const mulLogAttr_t *pAttr,
		const char *psTag, const char *format, ...)
{
	(void)pAttr;
	mulAsyncFprintfBuf_t *buf = (mulAsyncFprintfBuf_t *)pCxt;
	if (!buf) {
		return;
	}

	// Write tag if provided
	if (psTag && psTag[0]) {
		int tagLen = (int)strlen(psTag);
		if (tagLen < buf->capacity - buf->len) {
			memcpy(buf->data + buf->len, psTag, (size_t)tagLen);
			buf->len += tagLen;
		}
	}

	// Format first part
	va_list args;
	va_start(args, format);
	int space = buf->capacity - buf->len;
	if (space > 0) {
		int n = vsnprintf(buf->data + buf->len, (size_t)space, format, args);
		if (n > 0) {
			if (n >= space) {
				buf->len = buf->capacity;  // Truncated
			} else {
				buf->len += n;
			}
		}
	}
	va_end(args);
}

void mul_async_fprintf_part(void *pCxt, const char *format, ...)
{
	mulAsyncFprintfBuf_t *buf = (mulAsyncFprintfBuf_t *)pCxt;
	if (!buf) {
		return;
	}

	va_list args;
	va_start(args, format);
	int space = buf->capacity - buf->len;
	if (space > 0) {
		int n = vsnprintf(buf->data + buf->len, (size_t)space, format, args);
		if (n > 0) {
			if (n >= space) {
				buf->len = buf->capacity;  // Truncated
			} else {
				buf->len += n;
			}
		}
	}
	va_end(args);
}

void mul_async_fprintf_seq_done(void *pCxt)
{
	mulAsyncFprintfBuf_t *buf = (mulAsyncFprintfBuf_t *)pCxt;
	if (!buf) {
		return;
	}

	mulAsyncFprintfLogger_t *logger = buf->pLogger;

	// Check for truncation
	if (buf->len >= buf->capacity) {
		__atomic_fetch_add(&logger->truncCount, 1, __ATOMIC_RELAXED);
		buf->len = buf->capacity - 1;  // Make room for newline
	}

	// Add newline
	buf->data[buf->len++] = '\n';

	// Queue the message
	enqueueBuf(logger, buf);
}
