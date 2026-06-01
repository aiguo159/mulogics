/*
@file unit_core.c

*/

#include <stdarg.h>

#include "mul/base/unit_core.h"
#include "mul/base/xio.h"

static GLOBAL_VAR mcuTestCallbacks_t _g_mulUnitCallbacksNull = {
	mcu_pass_msg_null,
	mcu_fail_msg_null,
	mcu_pre_test_cb_null,
	mcu_post_test_cb_null,
	mcu_pre_global_cb_null,
	mcu_post_global_cb_null,
	mcu_failed_test_cb_null,
	NULL
};

static GLOBAL_VAR mcuTestCallbacks_t _g_mulUnitCallbacksConsole = {
	mcu_pass_msg_print_conole,
	mcu_fail_msg_print_conole,
	mcu_pre_test_print_conole,
	mcu_post_test_print_conole,
	mcu_pre_global_print_conole,
	mcu_post_global_print_conole,
	mcu_failed_test_print_conole,
	NULL
};

#ifndef __KERNEL__

static GLOBAL_VAR mcuTestCallbacks_t _g_mulUnitCallbacksStderr = {
	mcu_pass_msg_to_file,
	mcu_fail_msg_to_file,
	mcu_pre_test_to_file,
	mcu_post_test_to_file,
	mcu_pre_global_to_file,
	mcu_post_global_to_file,
	mcu_failed_test_print_to_file,
	NULL,
};

void mcu_set_callbacks_print2stderr()
{
	_g_mulUnitCallbacksStderr.pCtxt = stderr;
	_g_mulUnitCallbacks = &_g_mulUnitCallbacksStderr;
}

#else

void mcu_set_callbacks_print2stderr()
{
	_g_mulUnitCallbacks = &_g_mulUnitCallbacksConsole;
}

#endif

GLOBAL_VAR mcuTestCallbacks_t *_g_mulUnitCallbacks =
		&_g_mulUnitCallbacksConsole;

GLOBAL_VAR mcuTestStats_t _g_mulUnitTestStatsDft = (mcuTestStats_t){0};

GLOBAL_VAR mcuTestFlags_t _g_mulUnitTestFlags = {
		.bStopAt1stExpectFail = false,
		.bStopAt1stFnFail = false,
#ifdef DEBUG
		.bPrintTestPassMsg = true
#else
		.bPrintTestPassMsg = false
#endif
};

#ifdef __KERNEL__
GLOBAL_VAR mcuTestLocalCtxt_t _gtl_mulUnitLocalCtxt;
#else
GLOBAL_VAR thread_local mcuTestLocalCtxt_t _gtl_mulUnitLocalCtxt;
#endif

void _mcu_on_test_fn_done()
{
	if (_gtl_mulUnitLocalCtxt.pGlobalTestStats) {
		mcuTestStats_t *pts = _gtl_mulUnitLocalCtxt.pGlobalTestStats;
		pts->testExpFailCnt += _gtl_mulUnitLocalCtxt.nExpFailCnt;
		pts->testExpTotCnt  += _gtl_mulUnitLocalCtxt.nExpTotCnt;
		++(pts->testFnTotCnt);
		if (_gtl_mulUnitLocalCtxt.nExpFailCnt > 0) {
			++(pts->testFnFailCnt);
		}
	}
	_g_mulUnitCallbacks->pf_post_test(_g_mulUnitCallbacks->pCtxt,
			_gtl_mulUnitLocalCtxt.psGrpName,
			_gtl_mulUnitLocalCtxt.psFnName,
			_gtl_mulUnitLocalCtxt.nExpTotCnt,
			_gtl_mulUnitLocalCtxt.nExpFailCnt);
}

void mcu_set_callbacks_null(void)
{
	_g_mulUnitCallbacks = &_g_mulUnitCallbacksNull;
}

void mcu_set_callbacks_print2console(void)
{
	_g_mulUnitCallbacks = &_g_mulUnitCallbacksConsole;
}

void mcu_pass_msg_null(void* UNUSED_ARG(pCtxt),
		const char* UNUSED_ARG(psFileName), int UNUSED_ARG(nLineNum),
		const char *psTestName, const char *psTestExp,
		int UNUSED_ARG(nTestCnt), int UNUSED_ARG(nFailCnt),
		const char* UNUSED_ARG(psMsgFmt), ...)
{}

void mcu_fail_msg_null(void* UNUSED_ARG(pCtxt),
		const char* UNUSED_ARG(psFileName), int UNUSED_ARG(nLineNum),
		const char *psTestName, const char *psTestExp,
		int UNUSED_ARG(nTestCnt), int UNUSED_ARG(nFailCnt),
		const char* UNUSED_ARG(psMsgFmt), ...)
{}

void mcu_pre_test_cb_null(void* UNUSED_ARG(pCtxt),
		const char *UNUSED_ARG(psGrpName), const char* UNUSED_ARG(psName),
		int UNUSED_ARG(bStopAtFirstFail))
{}

void mcu_post_test_cb_null(void* UNUSED_ARG(pCtxt),
		const char *UNUSED_ARG(psGrpName), const char* UNUSED_ARG(psName),
		int UNUSED_ARG(nTestCnt), int UNUSED_ARG(nFailCnt))
{}

void mcu_pre_global_cb_null(void* UNUSED_ARG(pCtxt),
		const char *UNUSED_ARG(psMsg), int UNUSED_ARG(bStopGroupAtFirstFail))
{}

void mcu_post_global_cb_null(void* UNUSED_ARG(pCtxt),
		const char *UNUSED_ARG(psMsg), const mcuTestStats_t *UNUSED_ARG(stats))
{}

void mcu_failed_test_cb_null(void* UNUSED_ARG(pCtxt),
		const char *UNUSED_ARG(psGrpName), const char *UNUSED_ARG(psFnName))
{}

#ifdef __KERNEL__
#define UNIT_PRINTF printk
#define UNIT_VPRINTF vprintk
#else
#define UNIT_PRINTF printf
#define UNIT_VPRINTF vprintf
#endif

#define TMSG_IDENT_STR "  "
#define UMSG_IDENT_STR "    "

#ifdef __KERNEL__
void mcu_pass_msg_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psFileName, int nLineNum,
		const char *UNUSED_ARG(psTestName), const char *psTestExp,
		int nTestCnt, int nFailCnt,
		const char *psMsgFmt, ...)
{
	UNIT_PRINTF(TMSG_IDENT_STR _MUL_UNIT_PASS_MSG_FMT "\n",
			_MUL_UNIT_PASS_MSG_DATA);
	if (psMsgFmt) {
		va_list args;
		va_start(args, psMsgFmt);
		UNIT_VPRINTF(psMsgFmt, args);
		va_end (args);
	}
}
#else

void mcu_pass_msg_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psFileName, int nLineNum,
		const char *UNUSED_ARG(psTestName), const char *psTestExp,
		int nTestCnt, int nFailCnt,
		const char *psMsgFmt, ...)
{
	UNIT_PRINTF(TMSG_IDENT_STR _MUL_UNIT_PASS_MSG_FMT "\n",
			_MUL_UNIT_PASS_MSG_DATA);
	if (psMsgFmt) {
		va_list args;
		va_start(args, psMsgFmt);
		UNIT_PRINTF("%s", UMSG_IDENT_STR);
		UNIT_VPRINTF(psMsgFmt, args);
		UNIT_PRINTF("\n");
		va_end (args);
		//printf("-> '%s'\n", psMsgFmt);
	}
}
#endif

void mcu_fail_msg_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psFileName, int nLineNum,
		const char *psTestName, const char *psTestExp,
		int nTestCnt, int nFailCnt,
		const char *psMsgFmt, ...)
{
	if (psMsgFmt) {
		UNIT_PRINTF(_MUL_CONSOLE_ANSI_COLOR_RED
				TMSG_IDENT_STR _MUL_UNIT_FAIL_MSG_FMT "\n",
				_MUL_UNIT_FAIL_MSG_DATA);
		va_list args;
		va_start(args, psMsgFmt);
		UNIT_PRINTF("%s", UMSG_IDENT_STR);
		UNIT_VPRINTF(psMsgFmt, args);
		UNIT_PRINTF(_MUL_CONSOLE_ANSI_COLOR_RESET "\n");
		va_end (args);
	} else {
		UNIT_PRINTF(_MUL_CONSOLE_ANSI_COLOR_RED
				TMSG_IDENT_STR _MUL_UNIT_FAIL_MSG_FMT "\n"
				_MUL_CONSOLE_ANSI_COLOR_RESET,
				_MUL_UNIT_FAIL_MSG_DATA);
	}
}

void mcu_pre_test_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psGrpName, const char *psTestFnName, int bStopOnFirstFail)
{
	UNIT_PRINTF(_MUL_UNIT_PRE_TEST_MSG_FMT "\n",
			_MUL_UNIT_PRE_TEST_MSG_DATA(
					psGrpName, psTestFnName, bStopOnFirstFail));
}

void mcu_post_test_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psGrpName, const char *psTestFnName,
		int nTestCnt, int nFailCnt)
{
	if (nFailCnt > 0) {
		UNIT_PRINTF(_MUL_CONSOLE_ANSI_COLOR_RED
				_MUL_UNIT_TEST_SUMMARY_WITH_FAIL_FMT
				_MUL_CONSOLE_ANSI_COLOR_RESET "\n",
				_MUL_UNIT_TEST_SUMMARY_WITH_FAIL_DATA(
						psGrpName, psTestFnName, nTestCnt, nFailCnt));
	} else {
		UNIT_PRINTF(_MUL_UNIT_TEST_SUMMARY_ALL_PASS_FMT "\n",
				_MUL_UNIT_TEST_SUMMARY_ALL_PASS_DATA(
						psGrpName, psTestFnName, nTestCnt));
	}
}

void mcu_pre_global_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psGrpName, int bStopGroupAtFirstFail)
{
	UNIT_PRINTF(_MUL_UNIT_PRE_GLOBAL_FMT "\n",
			_MUL_UNIT_PRE_GLOBAL_DATA(psGrpName, bStopGroupAtFirstFail));
}

void mcu_post_global_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psGrpName, const mcuTestStats_t *stats)
{
	if (stats->testExpFailCnt > 0) {
		UNIT_PRINTF(_MUL_CONSOLE_ANSI_COLOR_RED _MUL_UNIT_GLOBAL_SUM_FAIL_FMT
				_MUL_CONSOLE_ANSI_COLOR_RESET "\n",
				_MUL_UNIT_GLOBAL_SUM_FAIL_DATA(psGrpName,
						stats->testExpTotCnt, stats->testExpFailCnt));
	} else {
		UNIT_PRINTF(_MUL_UNIT_GLOBAL_SUM_ALL_PASS_FMT "\n",
				_MUL_UNIT_GLOBAL_SUM_ALL_PASS_DATA(
						psGrpName, stats->testExpTotCnt));
	}

	int nPass = stats->testFnTotCnt - stats->testFnFailCnt;
	UNIT_PRINTF(_MUL_UNIT_GLOBAL_TOT_PASS_FMT "\n",
			_MUL_UNIT_GLOBAL_TOT_PASS_DATA(
					psGrpName, stats->testFnTotCnt, nPass));
	if (stats->testFnFailCnt > 0) {
		UNIT_PRINTF(_MUL_CONSOLE_ANSI_COLOR_RED _MUL_UNIT_GLOBAL_TOT_FAIL_FMT
				_MUL_CONSOLE_ANSI_COLOR_RESET "\n",
				_MUL_UNIT_GLOBAL_TOT_FAIL_DATA(
						psGrpName, stats->testFnTotCnt, stats->testFnFailCnt));
	}
}

void mcu_failed_test_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psGrpName, const char *psFnName)
{
	if (psFnName) {
		UNIT_PRINTF(_MUL_CONSOLE_ANSI_COLOR_RED _MUL_UNIT_FAILED_TEST_FMT
				_MUL_CONSOLE_ANSI_COLOR_RESET "\n",
				_MUL_UNIT_FAILED_TEST_DATA(psGrpName, psFnName));
	}
}

#ifndef __KERNEL__

void mcu_pass_msg_to_file(void *pFile,
		const char *psFileName, int nLineNum,
		const char *UNUSED_ARG(psTestName), const char *psTestExp,
		int nTestCnt, int nFailCnt,
		const char *psMsgFmt, ...)
{
	fprintf((FILE*)pFile, TMSG_IDENT_STR _MUL_UNIT_PASS_MSG_FMT "\n",
			_MUL_UNIT_PASS_MSG_DATA);
	if (psMsgFmt) {
		va_list args;
		va_start(args, psMsgFmt);
		fprintf((FILE*)pFile, UMSG_IDENT_STR);
		vfprintf((FILE*)pFile, psMsgFmt, args);
		fprintf((FILE*)pFile, "\n");
		va_end (args);
	}
}

void mcu_fail_msg_to_file(void *pFile,
		const char *psFileName, int nLineNum,
		const char *psTestName, const char *psTestExp,
		int nTestCnt, int nFailCnt,
		const char *psMsgFmt, ...)
{
	fprintf((FILE*)pFile, _MUL_CONSOLE_ANSI_COLOR_RED
			TMSG_IDENT_STR _MUL_UNIT_FAIL_MSG_FMT "\n",
			_MUL_UNIT_FAIL_MSG_DATA);
	if (psMsgFmt) {
		va_list args;
		va_start(args, psMsgFmt);
		fprintf((FILE*)pFile, UMSG_IDENT_STR);
		vfprintf((FILE*)pFile, psMsgFmt, args);
		fprintf((FILE*)pFile, _MUL_CONSOLE_ANSI_COLOR_RESET);
		fprintf((FILE*)pFile, "\n");
		va_end (args);
	} else {
		fprintf((FILE*)pFile, _MUL_CONSOLE_ANSI_COLOR_RESET);
	}
}

void mcu_pre_test_to_file(void *pFile,
		const char *psGrpName, const char *psTestFnName, int bStopOnFirstFail)
{
	fprintf((FILE*)pFile, _MUL_UNIT_PRE_TEST_MSG_FMT "\n",
			_MUL_UNIT_PRE_TEST_MSG_DATA(
					psGrpName, psTestFnName, bStopOnFirstFail));
}

void mcu_post_test_to_file(void *pFile,
		const char *psGrpName, const char *psTestFnName,
		int nTestCnt, int nFailCnt)
{
	if (nFailCnt > 0) {
		fprintf((FILE*)pFile,
				"[  FAILED ] " _MUL_UNIT_TEST_SUMMARY_WITH_FAIL_FMT "\n",
				_MUL_UNIT_TEST_SUMMARY_WITH_FAIL_DATA(
						psGrpName, psTestFnName, nTestCnt, nFailCnt));
	} else {
		fprintf((FILE*)pFile, _MUL_UNIT_TEST_SUMMARY_ALL_PASS_FMT "\n",
				_MUL_UNIT_TEST_SUMMARY_ALL_PASS_DATA(  \
						psGrpName, psTestFnName, nTestCnt));
	}
}

void mcu_pre_global_to_file(void *pFile,
		const char *psGrpName, int bStopGroupAtFirstFail)
{
	fprintf((FILE*)pFile, _MUL_UNIT_PRE_GLOBAL_FMT "\n",
			_MUL_UNIT_PRE_GLOBAL_DATA(psGrpName, bStopGroupAtFirstFail));
}

void mcu_post_global_to_file(void *pFile,
		const char *psGrpName, const mcuTestStats_t *stats)
{
	if (stats->testExpFailCnt > 0) {
		fprintf((FILE*)pFile, _MUL_UNIT_GLOBAL_SUM_FAIL_FMT "\n",
				_MUL_UNIT_GLOBAL_SUM_FAIL_DATA(psGrpName,
						stats->testExpTotCnt, stats->testExpFailCnt));
	} else {
		fprintf((FILE*)pFile,
				_MUL_UNIT_GLOBAL_SUM_ALL_PASS_FMT "\n",
				_MUL_UNIT_GLOBAL_SUM_ALL_PASS_DATA(
						psGrpName, stats->testExpTotCnt));
	}
	int nPass = stats->testFnTotCnt - stats->testFnFailCnt;
	fprintf((FILE*)pFile, _MUL_UNIT_GLOBAL_TOT_PASS_FMT "\n",
			_MUL_UNIT_GLOBAL_TOT_PASS_DATA(
					psGrpName, stats->testFnTotCnt, nPass));
	if (stats->testFnFailCnt > 0) {
		fprintf((FILE*)pFile,
				_MUL_UNIT_GLOBAL_TOT_FAIL_FMT "\n",
				_MUL_UNIT_GLOBAL_TOT_FAIL_DATA(
						psGrpName, stats->testFnTotCnt, stats->testFnFailCnt));
	}
}

void mcu_failed_test_print_to_file(void *pFile,
		const char *psGrpName, const char *psFnName)
{
	if (psFnName) {
		fprintf((FILE*)pFile,
				_MUL_CONSOLE_ANSI_COLOR_RED _MUL_UNIT_FAILED_TEST_FMT
				_MUL_CONSOLE_ANSI_COLOR_RESET "\n",
				_MUL_UNIT_FAILED_TEST_DATA(psGrpName, psFnName));
	}
}

#endif
