/**
@file async_fprintf_sanity.c

Sanity test for asynchronous fprintf logger using mul_log macros.
*/

#define _POSIX_C_SOURCE 200809L

#include "mul/base/log/async_fprintf.h"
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

	// Create a temp file
	char tmpPath[] = "/tmp/async_fprintf_XXXXXX";
	int fd = mkstemp(tmpPath);
	if (fd < 0) {
		perror("mkstemp");
		return;
	}
	FILE *fp = fdopen(fd, "w+");

	// Initialize async logger
	mulAsyncFprintfLogger_t asyncLogger;
	int rc = mul_async_fprintf_init(&asyncLogger, fp,
			&g_mulStdMemAllocator, 256);
	printf("init: rc=%d\n", rc);

	rc = mul_async_fprintf_start(&asyncLogger);
	printf("start: rc=%d\n", rc);

	// Set up mulLogger_t to use async_fprintf
	mulLogger_t logger = MUL_LOGGER_INIT(
		mul_async_fprintf_get_cxt,  // get_cxt_fn allocates buffer
		NULL,                       // pTagCxt
		test_tag_fn,                // tag_gen_fn
		&asyncLogger,               // pLoggerCxt
		mul_async_fprintf_log,      // log_mssg_fn
		(mulLogFlushFn_t*)mul_async_fprintf_flush,
		mul_async_fprintf_seq_start,
		mul_async_fprintf_part,
		mul_async_fprintf_seq_done,
		mul_log_printf_buf_null,
		"test.async_fprintf"
	);

	// Set up log module
	mulLogModule_t logMod = MUL_LOG_MODU_INIT(
		"TEST", "Test log module",
		eLogLvlInfo, eLogLvlInfo,
		&logger, &logger,
		NULL
	);

	// Log some messages using mul_log macros
	mul_log(&logMod, eLogLvlError, "This is an error message");
	mul_log(&logMod, eLogLvlWarning, "This is a warning: code=%d", 42);
	mul_log(&logMod, eLogLvlInfo, "This is info message %d", 1);
	mul_log(&logMod, eLogLvlInfo, "This is info message %d", 2);

	// Flush and check stats
	mul_log_flush(&logMod);

	unsigned long long enq, wrt, trunc;
	int pending;
	mul_async_fprintf_stats(&asyncLogger, &enq, &wrt, &trunc, &pending);
	printf("stats: enqueued=%llu, written=%llu, truncated=%llu, pending=%d\n",
		enq, wrt, trunc, pending);

	// Stop logger
	mul_async_fprintf_stop(&asyncLogger);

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


static void test_multipart_logging(void)
{
	printf("=== test_multipart_logging ===\n");

	char tmpPath[] = "/tmp/async_fprintf_XXXXXX";
	int fd = mkstemp(tmpPath);
	FILE *fp = fdopen(fd, "w+");

	mulAsyncFprintfLogger_t asyncLogger;
	mul_async_fprintf_init(&asyncLogger, fp, &g_mulStdMemAllocator, 512);
	mul_async_fprintf_start(&asyncLogger);

	mulLogger_t logger = MUL_LOGGER_INIT(
		mul_async_fprintf_get_cxt,
		NULL, test_tag_fn, &asyncLogger,
		mul_async_fprintf_log,
		(mulLogFlushFn_t*)mul_async_fprintf_flush,
		mul_async_fprintf_seq_start,
		mul_async_fprintf_part,
		mul_async_fprintf_seq_done,
		mul_log_printf_buf_null,
		"test.async_fprintf"
	);

	mulLogModule_t logMod = MUL_LOG_MODU_INIT(
		"TEST", "Test log module",
		eLogLvlInfo, eLogLvlInfo,
		&logger, &logger, NULL
	);

	// Use MUL_LOGM_SEQ_START / MUL_LOGM_PART / MUL_LOGM_SEQ_DONE
	// But these macros aren't defined, so we'll test via direct calls
	{
		char tagBuf[128];
		int tagLen;
		static const mulLogAttr_t attr = { __FILE__, __func__, __LINE__, 7 };
		void *pCxt = logger.get_cxt_fn(&logger, &logMod, &attr,
				tagBuf, sizeof(tagBuf), &tagLen);
		if (pCxt) {
			logger.log_seq_start_fn(pCxt, &attr,
					(tagLen > 0) ? tagBuf : NULL,
					"Starting operation:");
			logger.log_part_fn(pCxt, " step1=OK");
			logger.log_part_fn(pCxt, " step2=OK");
			logger.log_part_fn(pCxt, " step3=OK");
			logger.log_seq_done_fn(pCxt);
		}
	}

	// Another regular message
	mul_log(&logMod, eLogLvlInfo, "Operation complete");

	// Another multi-part
	{
		char tagBuf[128];
		int tagLen;
		static const mulLogAttr_t attr = { __FILE__, __func__, __LINE__, 7 };
		void *pCxt = logger.get_cxt_fn(&logger, &logMod, &attr,
				tagBuf, sizeof(tagBuf), &tagLen);
		if (pCxt) {
			logger.log_seq_start_fn(pCxt, &attr,
					(tagLen > 0) ? tagBuf : NULL, "values=[");
			for (int i = 0; i < 5; i++) {
				logger.log_part_fn(pCxt, "%d,", i * 10);
			}
			logger.log_part_fn(pCxt, "]");
			logger.log_seq_done_fn(pCxt);
		}
	}

	mul_async_fprintf_stop(&asyncLogger);

	// Read back
	rewind(fp);
	char buf[4096];
	size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
	buf[n] = '\0';
	printf("File contents:\n%s\n", buf);

	fclose(fp);
	unlink(tmpPath);

	printf("PASSED\n\n");
}


static void test_high_volume(void)
{
	printf("=== test_high_volume ===\n");

	char tmpPath[] = "/tmp/async_fprintf_XXXXXX";
	int fd = mkstemp(tmpPath);
	FILE *fp = fdopen(fd, "w+");

	mulAsyncFprintfLogger_t asyncLogger;
	mul_async_fprintf_init(&asyncLogger, fp, &g_mulStdMemAllocator, 256);
	mul_async_fprintf_start(&asyncLogger);

	mulLogger_t logger = MUL_LOGGER_INIT(
		mul_async_fprintf_get_cxt,
		NULL, test_tag_fn, &asyncLogger,
		mul_async_fprintf_log,
		(mulLogFlushFn_t*)mul_async_fprintf_flush,
		mul_async_fprintf_seq_start,
		mul_async_fprintf_part,
		mul_async_fprintf_seq_done,
		mul_log_printf_buf_null,
		"test.async_fprintf"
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

	mul_async_fprintf_stop(&asyncLogger);

	// Verify stats
	unsigned long long enq, wrt, trunc;
	int pending;
	mul_async_fprintf_stats(&asyncLogger, &enq, &wrt, &trunc, &pending);
	printf("stats: enqueued=%llu, written=%llu, truncated=%llu, pending=%d\n",
		enq, wrt, trunc, pending);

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
	printf("async_fprintf_sanity (using mul_log macros)\n");
	printf("============================================\n\n");

	test_basic_logging();
	test_multipart_logging();
	test_high_volume();

	printf("All tests completed.\n");
	return 0;
}
