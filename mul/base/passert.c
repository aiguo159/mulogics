/*
@file passert.c
*/

#include <stdarg.h>

#include "mul/base/passert.h"

static void _mul_assert_log_dummy(void* UNUSED_ARG(pCtxt),
		const char* UNUSED_ARG(psExpr), const char* UNUSED_ARG(psFnName),
		const char* UNUSED_ARG(psFile), int UNUSED_ARG(nLine))
{
}

static void _mul_assert_msg_log_dummy(void* UNUSED_ARG(pCtxt),
		const char* UNUSED_ARG(psExpr), const char* UNUSED_ARG(psFnName),
		const char* UNUSED_ARG(psFile), int UNUSED_ARG(nLine),
		const char* UNUSED_ARG(psFmt), ...)
{
}

static void _mul_prog_err_log_dummy(void* UNUSED_ARG(pCtxt),
		const char* UNUSED_ARG(psFnName), const char* UNUSED_ARG(psFile),
		int UNUSED_ARG(nLine), const char* UNUSED_ARG(psFmt), ...)
{
}

#define _ASSERT_LOG(log_printf, pCtxt, psExpr, psFnName, psFile, nLine)  \
	log_printf(pCtxt, "assertion failed (%s) in %s() @%s#%d", psExpr,  \
			psFnName, psFile, nLine)

#define _ASSERT_LOG_MSG(  \
	log_printf, log_vprintf, pCtxt, psExpr, psFnName, psFile, nLine, fmt, ...)  \
	do {  \
		log_printf(pCtxt, "assertion failed (%s) in %s() @%s#%d: ", psExpr,  \
				psFnName, psFile, nLine);  \
		{  \
			va_list arguments;  \
			va_start(arguments, fmt);  \
			log_vprintf(pCtxt, fmt, arguments);  \
			va_end(arguments);  \
		}  \
	} while (0)

#define _PROG_ERR_LOG(  \
	log_printf, log_vprintf, pCtxt, psFnName, psFile, nLine, fmt)  \
	do {  \
		log_printf(pCtxt, "Internal error in %s() @%s#%d: ", psFnName, psFile,  \
				nLine);  \
		{  \
			va_list arguments;  \
			va_start(arguments, fmt);  \
			log_vprintf(pCtxt, fmt, arguments);  \
			va_end(arguments);  \
		}  \
	} while (0)

#ifdef __KERNEL__

#include <linux/kernel.h>
#include <linux/printk.h>

#define _LOG_PRINTK(pCtxt, ...) printk(__VA_ARGS__)
#define _LOG_VPRINTK(pCtxt, ...) vprintk(__VA_ARGS__)

static void _mul_assert_log2console(void* pCtxt, const char* psExpr,
		const char* psFnName, const char* psFile, int nLine)
{
	_ASSERT_LOG(_LOG_PRINTK, 0, psExpr, psFnName, psFile, nLine);
	printk("\n");
}

static void _mul_assert_msg_log2console(void* pCtxt, const char* psExpr,
		const char* psFnName, const char* psFile, int nLine, const char* psFmt, ...)
{
	_ASSERT_LOG_MSG(
			_LOG_PRINTK, _LOG_VPRINTK, 0, psExpr, psFnName, psFile, nLine, psFmt);
	printk("\n");
}

static void _mul_prog_err_log2console(void* pCtxt, const char* psFnName,
		const char* psFile, int nLine, const char* psFmt, ...)
{
	_PROG_ERR_LOG(_LOG_PRINTK, _LOG_VPRINTK, 0, psFnName, psFile, nLine, psFmt);
	printk("\n");
}

#else // KERNEL

#include <stdio.h>
#include <stdlib.h>

#define _LOG_PRINTF(_pCtxt, ...) printf(__VA_ARGS__)
#define _LOG_VPRINTF(_pCtxt, ...) vprintf(__VA_ARGS__)

static void _mul_assert_log2console(void* pCtxt, const char* psExpr,
		const char* psFnName, const char* psFile, int nLine)
{
	_ASSERT_LOG(_LOG_PRINTF, 0, psExpr, psFnName, psFile, nLine);
	printf("\n");
	fflush(stdout);
}

static void _mul_assert_msg_log2console(void* pCtxt, const char* psExpr,
		const char* psFnName, const char* psFile, int nLine, const char* psFmt, ...)
{
	_ASSERT_LOG_MSG(
			_LOG_PRINTF, _LOG_VPRINTF, 0, psExpr, psFnName, psFile, nLine, psFmt);
	printf("\n");
	fflush(stdout);
}

static void _mul_prog_err_log2console(void* pCtxt, const char* psFnName,
		const char* psFile, int nLine, const char* psFmt, ...)
{
	_PROG_ERR_LOG(_LOG_PRINTF, _LOG_VPRINTF, 0, psFnName, psFile, nLine, psFmt);
	printf("\n");
	fflush(stdout);
}

static void _mul_assert_log2file(void* pCtxt, const char* psExpr,
		const char* psFnName, const char* psFile, int nLine)
{
	_ASSERT_LOG(fprintf, (FILE*)pCtxt, psExpr, psFnName, psFile, nLine);
	fprintf((FILE*)pCtxt, "\n");
	fflush((FILE*)pCtxt);
}

static void _mul_assert_msg_log2file(void* pCtxt, const char* psExpr,
		const char* psFnName, const char* psFile, int nLine, const char* psFmt, ...)
{
	_ASSERT_LOG_MSG(fprintf, vfprintf, (FILE*)pCtxt, psExpr, psFnName, psFile,
			nLine, psFmt);
	fprintf((FILE*)pCtxt, "\n");
	fflush((FILE*)pCtxt);
}

static void _mul_prog_err_log2file(void* pCtxt, const char* psFnName,
		const char* psFile, int nLine, const char* psFmt, ...)
{
	_PROG_ERR_LOG(
			fprintf, vfprintf, (FILE*)pCtxt, psFnName, psFile, nLine, psFmt);
	fprintf((FILE*)pCtxt, "\n");
	fflush((FILE*)pCtxt);
}

void mul_assert_set_log2stderr(void)
{
	_g_mulAssertLogger = MUL_ASSERT_LOGGER_INIT(stderr, _mul_assert_log2file,
			_mul_assert_msg_log2file, _mul_prog_err_log2file);
}

void mul_assert_set_log2file(FILE* pf)
{
	_g_mulAssertLogger = MUL_ASSERT_LOGGER_INIT(pf, _mul_assert_log2file,
			_mul_assert_msg_log2file, _mul_prog_err_log2file);
}

#endif

#define _MUL_ASSERT_LOG2CONSOLE  \
	MUL_ASSERT_LOGGER_INIT_G(0, _mul_assert_log2console,  \
			_mul_assert_msg_log2console, _mul_prog_err_log2console)

mulAssertLogger_t _g_mulAssertLogger = _MUL_ASSERT_LOG2CONSOLE;

void mul_assert_set_log2console(void)
{
	_g_mulAssertLogger = (mulAssertLogger_t)_MUL_ASSERT_LOG2CONSOLE;
}

void mul_assert_set_logger(mulAssertLogger_t* logger)
{
	_g_mulAssertLogger = *logger;
}

void mul_assert_set_dummy_logger(void)
{
	_g_mulAssertLogger = MUL_ASSERT_LOGGER_INIT(NULL, _mul_assert_log_dummy,
			_mul_assert_msg_log_dummy, _mul_prog_err_log_dummy);
}
