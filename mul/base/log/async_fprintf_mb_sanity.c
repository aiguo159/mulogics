/**
@file async_fprintf_mb_sanity.c

Sanity test for asynchronous fprintf logger with multi-buffer support,
using mul_log macros.
*/

#define _POSIX_C_SOURCE 200809L

#include "mul/base/log/async_fprintf_mb.h"
#include "mul/base/log.h"
#include "mul/base/malloc_fn.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


/// Simple tag function that generates "[LEVEL] " prefix.
static int test_tag_fn(void *pCxt, mulLogModule_t *pMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz)
{
	(void)pCxt;
	(void)pMod;
	static const char *lvlNames[] = {
		"ALWAYS", "FATAL", "ALERT", "CRIT", "ERROR",
		"WARN", "NOTICE", "INFO", "DBG", "VERBOSE"
	};
	int lvl = pAttr->nLvl_;
	if (lvl < 0) lvl = 0;
	if (lvl > 9) lvl = 9;
	return snprintf(pTagBuf, nBufSz, "[%s] ", lvlNames[lvl]);
}


static void test_basic_logging(void)
{
	printf("=== test_basic_logging ===\n");

	char tmpPath[] = "/tmp/async_fprintf_mb_XXXXXX";
	int fd = mkstemp(tmpPath);
	if (fd < 0) {
		perror("mkstemp");
		return;
	}
	FILE *fp = fdopen(fd, "w+");

	mulAsyncFprintfMbLogger_t asyncLogger;
	int rc = mul_async_fprintf_mb_init(&asyncLogger, fp,
			&g_mulStdMemAllocator, 256);
	printf("init: rc=%d\n", rc);

	rc = mul_async_fprintf_mb_start(&asyncLogger);
	printf("start: rc=%d\n", rc);

	mulLogger_t logger = MUL_LOGGER_INIT(
		mul_async_fprintf_mb_get_cxt,
		NULL, test_tag_fn, &asyncLogger,
		mul_async_fprintf_mb_log,
		(mulLogFlushFn_t*)mul_async_fprintf_mb_flush,
		mul_async_fprintf_mb_seq_start,
		mul_async_fprintf_mb_part,
		mul_async_fprintf_mb_seq_done,
		mul_log_printf_buf_null,
		"test.async_fprintf_mb"
	);

	mulLogModule_t logMod = MUL_LOG_MODU_INIT(
		"TEST", "Test log module",
		eLogLvlInfo, eLogLvlInfo,
		&logger, &logger, NULL
	);

	// Log some messages using mul_log macros
	for (int i = 0; i < 10; i++) {
		mul_log(&logMod, eLogLvlInfo,
			"This is message %d from the multi-buffer async logger", i);
	}

	mul_log_flush(&logMod);

	unsigned long long enq, wrt, chunks;
	int pending;
	mul_async_fprintf_mb_stats(&asyncLogger, &enq, &wrt, &chunks, &pending);
	printf("stats: enqueued=%llu, written=%llu, chunks=%llu, pending=%d\n",
		enq, wrt, chunks, pending);

	mul_async_fprintf_mb_stop(&asyncLogger);

	// Read back the file
	rewind(fp);
	char buf[4096];
	size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
	buf[n] = '\0';
	printf("File contents (%zu bytes):\n%s\n", n, buf);

	fclose(fp);
	unlink(tmpPath);

	printf("PASSED\n\n");
}


static void test_multipart_long_message(void)
{
	printf("=== test_multipart_long_message ===\n");

	char tmpPath[] = "/tmp/async_fprintf_mb_XXXXXX";
	int fd = mkstemp(tmpPath);
	FILE *fp = fdopen(fd, "w+");

	mulAsyncFprintfMbLogger_t asyncLogger;
	// Small chunk size to force multiple chunks
	mul_async_fprintf_mb_init(&asyncLogger, fp, &g_mulStdMemAllocator, 32);
	mul_async_fprintf_mb_start(&asyncLogger);

	mulLogger_t logger = MUL_LOGGER_INIT(
		mul_async_fprintf_mb_get_cxt,
		NULL, test_tag_fn, &asyncLogger,
		mul_async_fprintf_mb_log,
		(mulLogFlushFn_t*)mul_async_fprintf_mb_flush,
		mul_async_fprintf_mb_seq_start,
		mul_async_fprintf_mb_part,
		mul_async_fprintf_mb_seq_done,
		mul_log_printf_buf_null,
		"test.async_fprintf_mb"
	);

	mulLogModule_t logMod = MUL_LOG_MODU_INIT(
		"TEST", "Test log module",
		eLogLvlInfo, eLogLvlInfo,
		&logger, &logger, NULL
	);

	// Create a long multi-part message using direct API calls
	{
		char tagBuf[128];
		int tagLen;
		static const mulLogAttr_t attr = { __FILE__, __func__, __LINE__, 7 };
		void *pCxt = logger.get_cxt_fn(&logger, &logMod, &attr,
				tagBuf, sizeof(tagBuf), &tagLen);
		if (pCxt) {
			logger.log_seq_start_fn(pCxt, &attr,
					(tagLen > 0) ? tagBuf : NULL, "Data: ");
			for (int i = 0; i < 50; i++) {
				logger.log_part_fn(pCxt, "ABCDEFGH%02d-", i);
			}
			logger.log_seq_done_fn(pCxt);
		}
	}

	// Check stats before stop
	unsigned long long enq, wrt, chunks;
	int pending;
	mul_async_fprintf_mb_stats(&asyncLogger, &enq, &wrt, &chunks, &pending);
	printf("stats: chunks=%llu (should be > 1 for multi-chunk message)\n", chunks);

	mul_async_fprintf_mb_stop(&asyncLogger);

	// Read back
	rewind(fp);
	char buf[8192];
	size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
	buf[n] = '\0';
	printf("Message length: %zu bytes\n", n);
	printf("First 100 chars: %.100s...\n", buf);

	fclose(fp);
	unlink(tmpPath);

	if (chunks > 1) {
		printf("PASSED (multi-chunk allocation worked)\n\n");
	} else {
		printf("WARNING: expected multiple chunks\n\n");
	}
}


static void test_high_volume(void)
{
	printf("=== test_high_volume ===\n");

	char tmpPath[] = "/tmp/async_fprintf_mb_XXXXXX";
	int fd = mkstemp(tmpPath);
	FILE *fp = fdopen(fd, "w+");

	mulAsyncFprintfMbLogger_t asyncLogger;
	mul_async_fprintf_mb_init(&asyncLogger, fp, &g_mulStdMemAllocator, 256);
	mul_async_fprintf_mb_start(&asyncLogger);

	mulLogger_t logger = MUL_LOGGER_INIT(
		mul_async_fprintf_mb_get_cxt,
		NULL, test_tag_fn, &asyncLogger,
		mul_async_fprintf_mb_log,
		(mulLogFlushFn_t*)mul_async_fprintf_mb_flush,
		mul_async_fprintf_mb_seq_start,
		mul_async_fprintf_mb_part,
		mul_async_fprintf_mb_seq_done,
		mul_log_printf_buf_null,
		"test.async_fprintf_mb"
	);

	mulLogModule_t logMod = MUL_LOG_MODU_INIT(
		"TEST", "Test log module",
		eLogLvlInfo, eLogLvlInfo,
		&logger, &logger, NULL
	);

	const int NUM_MSGS = 1000;
	for (int i = 0; i < NUM_MSGS; i++) {
		mul_log(&logMod, eLogLvlInfo,
			"Message number %04d with extra data to increase length", i);
	}

	mul_async_fprintf_mb_stop(&asyncLogger);

	// Verify stats
	unsigned long long enq, wrt, chunks;
	int pending;
	mul_async_fprintf_mb_stats(&asyncLogger, &enq, &wrt, &chunks, &pending);
	printf("stats: enqueued=%llu, written=%llu, chunks=%llu, pending=%d\n",
		enq, wrt, chunks, pending);

	// Count lines in file
	rewind(fp);
	int lines = 0;
	char buf[1024];
	while (fgets(buf, sizeof(buf), fp)) {
		lines++;
	}
	printf("Lines in file: %d (expected %d)\n", lines, NUM_MSGS);

	fclose(fp);
	unlink(tmpPath);

	if (lines == NUM_MSGS) {
		printf("PASSED\n\n");
	} else {
		printf("FAILED: line count mismatch\n\n");
	}
}


int main(void)
{
	printf("async_fprintf_mb_sanity (using mul_log macros)\n");
	printf("===============================================\n\n");

	test_basic_logging();
	test_multipart_long_message();
	test_high_volume();

	printf("All tests completed.\n");
	return 0;
}
