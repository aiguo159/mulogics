/*
@file _unit_core_internal.h

*/

#ifndef MUL_BASE__PRIV__UNIT_CORE_INTERNAL_H_
#define MUL_BASE__PRIV__UNIT_CORE_INTERNAL_H_

#ifndef MUL_BASE_UNIT_CORE_H_
#error "This header file is for inclusion in unit_core.h, must not be used outside of that."
#endif

#ifndef __cplusplus
#include <threads.h>
#endif

#ifndef __KERNEL__
#include <setjmp.h>
#endif

typedef struct {
	// If true, stop test upon first test expectation failure;
	bool bStopAt1stExpectFail;
	// If true, stop running further tests upon first test function failure.
	bool bStopAt1stFnFail;
	// If true, invoke call back function to print out message when a test
	// operation passes.
	bool bPrintTestPassMsg;
} mcuTestFlags_t;

// @todo: use atomics for global stats updates.

/// Test context.
typedef struct {
	mcuTestStats_t *pTestStats;
	void *pTestData;
} mcuTestGlobalCtxt_t;

/// Test context.
typedef struct {
	mcuTestStats_t *pGlobalTestStats;
	void *pTestData;
	const char *psGrpName;
	const char *psFnName;
	mulUnitTestFailMode_t bStopAt1stFail;
	int nExpTotCnt;
	int nExpFailCnt;
#ifndef __KERNEL__
	jmp_buf jmpBuf;
#endif
} mcuTestLocalCtxt_t;

extern GLOBAL_VAR mcuTestCallbacks_t *_g_mulUnitCallbacks;
extern GLOBAL_VAR mcuTestFlags_t _g_mulUnitTestFlags;
extern GLOBAL_VAR mcuTestStats_t _g_mulUnitTestStatsDft;

#ifdef __KERNEL__
extern GLOBAL_VAR mcuTestLocalCtxt_t _gtl_mulUnitLocalCtxt;
#else
extern GLOBAL_VAR thread_local mcuTestLocalCtxt_t _gtl_mulUnitLocalCtxt;
#endif

extern void _mcu_on_test_fn_done(void);

#ifdef __KERNEL__
#define _MUC_TEST_SETUP_JMP()  {
#else
#define _MUC_TEST_SETUP_JMP()  \
int nTestJmpBufVal = setjmp(_gtl_mulUnitLocalCtxt.jmpBuf);  \
if (nTestJmpBufVal) { goto label_MCU_DO_TEST_END; } {
#endif

#ifdef __KERNEL__
#define _MUC_TEST_JMP_ON_FAIL(failStopFlag)  \
if (failStopFlag) { goto label_MCU_DO_TEST_END; }
#else
#define _MUC_TEST_JMP_ON_FAIL(failStopFlag)  \
if (failStopFlag) { longjmp(_gtl_mulUnitLocalCtxt.jmpBuf, 1); }
#endif

#define _MCU_TEST_FAIL(stopFlag, expectationName, testAsStr, ...) \
do { ++_gtl_mulUnitLocalCtxt.nExpTotCnt;  \
	++_gtl_mulUnitLocalCtxt.nExpFailCnt;  \
	_g_mulUnitCallbacks->pf_print_fail_msg(_g_mulUnitCallbacks->pCtxt,  \
			__FILE__, __LINE__, expectationName, testAsStr,  \
			_gtl_mulUnitLocalCtxt.nExpTotCnt,  \
			_gtl_mulUnitLocalCtxt.nExpFailCnt, __VA_ARGS__);  \
	_MUC_TEST_JMP_ON_FAIL(stopFlag);  \
} while (0)

#define _MCU_TEST_PASS(expectationName, testAsStr, ...)  \
do { ++_gtl_mulUnitLocalCtxt.nExpTotCnt;  \
if (_g_mulUnitTestFlags.bPrintTestPassMsg) {  \
	_g_mulUnitCallbacks->pf_print_pass_msg(_g_mulUnitCallbacks->pCtxt,  \
			__FILE__, __LINE__, expectationName, testAsStr,  \
			_gtl_mulUnitLocalCtxt.nExpTotCnt,  \
			_gtl_mulUnitLocalCtxt.nExpFailCnt, __VA_ARGS__);  \
} } while (0)

#define _MCU_TEST_DO(expectationName, testEvalExpr, testAsStr) \
do { if (!(testEvalExpr)) {  \
		_MCU_TEST_FAIL(_gtl_mulUnitLocalCtxt.bStopAt1stFail,  \
				expectationName, testAsStr, NULL); }  \
	else { _MCU_TEST_PASS(expectationName, testAsStr, NULL); }  \
} while (0)

#define _MCU_TEST_DO_M(expectationName, testEvalExpr, testAsStr, ...)  \
do { if (!(testEvalExpr)) {  \
		_MCU_TEST_FAIL(_gtl_mulUnitLocalCtxt.bStopAt1stFail,  \
				expectationName, testAsStr, __VA_ARGS__); }  \
	else { _MCU_TEST_PASS(expectationName, testAsStr, NULL); }  \
} while (0)


#define _MCU_TEST_START(sTestGrpName, sTestFnName, testFailFlag,  \
		pTestGlobalCtxt) \
if (pTestGlobalCtxt) {  \
	if (pTestGlobalCtxt->pTestStats) {  \
		_gtl_mulUnitLocalCtxt.pGlobalTestStats = pTestGlobalCtxt->pTestStats;  \
	} else {  \
		_gtl_mulUnitLocalCtxt.pGlobalTestStats = &_g_mulUnitTestStatsDft;  \
	} _gtl_mulUnitLocalCtxt.pTestData = pTestGlobalCtxt->pTestData;  \
} else {  \
	_gtl_mulUnitLocalCtxt.pGlobalTestStats = &_g_mulUnitTestStatsDft;  \
	_gtl_mulUnitLocalCtxt.pTestData = NULL;  \
}  \
_gtl_mulUnitLocalCtxt.psGrpName = sTestGrpName;  \
_gtl_mulUnitLocalCtxt.psFnName = sTestFnName;  \
_gtl_mulUnitLocalCtxt.nExpTotCnt = 0;  \
_gtl_mulUnitLocalCtxt.nExpFailCnt = 0;  \
_gtl_mulUnitLocalCtxt.bStopAt1stFail = (  \
	(testFailFlag) == eMulUtFollowGlobalOnFail) \
	? (_g_mulUnitTestFlags.bStopAt1stExpectFail ? eMulUtStopOn1stFail : \
			eMulUtContinueOnFail) : testFailFlag;  \
_g_mulUnitCallbacks->pf_pre_test(_g_mulUnitCallbacks->pCtxt,  \
		sTestGrpName, sTestFnName, _gtl_mulUnitLocalCtxt.bStopAt1stFail);  \
_MUC_TEST_SETUP_JMP()

#define _MCU_DO_TEST_END_NO_RTN() \
} if (0) { goto label_MCU_DO_TEST_END; }  \
label_MCU_DO_TEST_END:  \
_mcu_on_test_fn_done();

#define _MCU_DO_TEST_END() \
_MCU_DO_TEST_END_NO_RTN()  \
return _gtl_mulUnitLocalCtxt.nExpFailCnt;

#define _MCU_TEST_END() _MCU_DO_TEST_END()

/// Global test initialization.
#define _MCU_TEST_INIT(sTestGrpName, testStatsPtr) \
do { *(testStatsPtr) = (mcuTestStats_t){0};  \
_g_mulUnitCallbacks->pf_pre_global(_g_mulUnitCallbacks->pCtxt,  \
		sTestGrpName, _g_mulUnitTestFlags.bStopAt1stFnFail); \
} while (0)

#define _MCU_TEST_DONE(sTestGrpName, testStatsPtr) \
_g_mulUnitCallbacks->pf_post_global(_g_mulUnitCallbacks->pCtxt,  \
		sTestGrpName, testStatsPtr);  \
return (0 - ((testStatsPtr)->testFnFailCnt));

#define _MCU_ON_TEST_FAIL(sTestGrpName, testStatsPtr) \
_g_mulUnitCallbacks->pf_post_global(_g_mulUnitCallbacks->pCtxt,  \
		sTestGrpName, testStatsPtr);  \
return (0 - ((testStatsPtr)->testFnFailCnt));

#if defined(MCU_NO_CONSOLE_COLOR_PRINT) || defined(__KERNEL__)
#define _MUL_CONSOLE_ANSI_COLOR_RED
#define _MUL_CONSOLE_ANSI_COLOR_RESET
#else
#define _MUL_CONSOLE_ANSI_COLOR_RED   "\x1b[31m"
#define _MUL_CONSOLE_ANSI_COLOR_RESET "\x1b[0m"
#endif

#define _MUL_UNIT_PASS_MSG_FMT  "passed @%s:%d (%d/%d): %s"
#define _MUL_UNIT_PASS_MSG_DATA psFileName, nLineNum, (nTestCnt - nFailCnt),  \
	nTestCnt, psTestExp
#define _MUL_UNIT_FAIL_MSG_FMT  "failed @%s:%d (%d/%d): %s"
#define _MUL_UNIT_FAIL_MSG_DATA  \
	psFileName, nLineNum, nFailCnt, nTestCnt, psTestExp

#define _MUL_UNIT_PRE_TEST_MSG_FMT "[ RUN     ] %s.%s: %s"
#define PRE_TEST_FLAG_STR(stopFlag)  \
	((stopFlag) ? "stop at 1st failure" : "continue at failure")

#define _MUL_UNIT_PRE_TEST_MSG_DATA(sTestGrpName, __testName, testFailFlag)  \
	(sTestGrpName) ? (sTestGrpName) : "", __testName,  \
			PRE_TEST_FLAG_STR(testFailFlag)

#define _MUL_UNIT_TEST_SUMMARY_ALL_PASS_FMT  \
	"[  PASSED ] %s.%s: %s%d expectation%spassed"

#define _MUL_UNIT_TEST_SUMMARY_ALL_PASS_DATA(sTestGrpName, sTestFnName,  \
		testExpTotCnt) \
(sTestGrpName) ? (sTestGrpName) : "", sTestFnName,  \
		(testExpTotCnt > 1) ? "all " : "",  \
				testExpTotCnt, (testExpTotCnt > 1) ? "s " : " "

#define _MUL_UNIT_TEST_SUMMARY_WITH_FAIL_FMT  \
"[  FAILED ] %s.%s: %d of %d expectation%s failed"

#define _MUL_UNIT_TEST_SUMMARY_WITH_FAIL_DATA(  \
		sTestGrpName, sTestFnName, testExpTotCnt, testExpFailCnt)  \
(sTestGrpName) ? (sTestGrpName) : "", sTestFnName, testExpFailCnt,  \
		testExpTotCnt, (testExpTotCnt > 1) ? "s" : ""

#define _MUL_UNIT_FN_FAIL_SUMMARY_FMT  \
"[ FAILED  ] %s%d of %d test%s"

#define _MUL_UNIT_FN_FAIL_SUMMARY_DATA(testExpTotCnt, testExpFailCnt)  \
(testExpTotCnt) == (testExpFailCnt) ? "all " : "", testExpFailCnt,  \
		testExpTotCnt, (testExpTotCnt) > 1 ? "s" : ""

#define _MUL_UNIT_FN_PASS_SUMMARY_FMT  \
"[ PASSED  ] %s%d of %d test%s"

#define _MUL_UNIT_FN_PASS_SUMMARY_DATA(testExpTotCnt, testPassCnt)  \
(testExpTotCnt) == (testPassCnt) ? "all " : "", testPassCnt, testExpTotCnt,  \
		(testExpTotCnt) > 1 ? "s" : ""

//[ Summary ]

#define _MUL_UNIT_PRE_GLOBAL_FMT  \
	"[=========] Running%s%s: %s"

#define _MUL_UNIT_PRE_GLOBAL_DATA(sTestGrpName, testFailFlag)  \
(sTestGrpName) ? " " : "", (sTestGrpName) ? (sTestGrpName) : "",  \
(testFailFlag) ? "stop at 1st failure" : "continue at failure"

#define _MUL_UNIT_GLOBAL_SUM_FAIL_FMT  \
"[ Summary ] %s%s%s%d of %d expectation%s failed"

#define _MUL_UNIT_GLOBAL_SUM_FAIL_DATA(sTestGrpName, testExpTotCnt,  \
		testExpFailCnt)  \
(sTestGrpName) ? (sTestGrpName) : "", (sTestGrpName) ? ": " : "",   \
(testExpTotCnt) == (testExpFailCnt) ? "all " : "",   \
testExpFailCnt, testExpTotCnt, (testExpTotCnt) > 1 ? "s" : ""

#define _MUL_UNIT_GLOBAL_SUM_ALL_PASS_FMT  \
"[ Summary ] %s%s%s%d expectation%spassed"

#define _MUL_UNIT_GLOBAL_SUM_ALL_PASS_DATA(sTestGrpName, testExpTotCnt)  \
(sTestGrpName) ? (sTestGrpName) : "",  \
(sTestGrpName) ? ": " : "", (testExpTotCnt > 1) ? "all " : "",  \
testExpTotCnt, (testExpTotCnt > 1) ? "s " : " "

#define _MUL_UNIT_GLOBAL_TOT_PASS_FMT  \
"[ PASSED  ] %s%s%s%d of %d test%s"

#define _MUL_UNIT_GLOBAL_TOT_PASS_DATA(sTestGrpName, testExpTotCnt, \
		testPassCnt)  \
(sTestGrpName) ? (sTestGrpName) : "", (sTestGrpName) ? ": " : "",   \
(testExpTotCnt) == (testPassCnt) ? "all " : "", testPassCnt, testExpTotCnt,  \
		(testExpTotCnt) > 1 ? "s" : ""

#define _MUL_UNIT_GLOBAL_TOT_FAIL_FMT  \
"[ FAILED  ] %s%s%s%d of %d test%s"

#define _MUL_UNIT_GLOBAL_TOT_FAIL_DATA(sTestGrpName, testExpTotCnt,  \
		testExpFailCnt)  \
(sTestGrpName) ? (sTestGrpName) : "", (sTestGrpName) ? ": " : "",   \
		(testExpTotCnt) == (testExpFailCnt) ? "all " : "", testExpFailCnt,  \
		testExpTotCnt, (testExpTotCnt) > 1 ? "s" : ""

#define _MUL_UNIT_FAILED_TEST_FMT "[ FAILED  ]   %s%s%s"

#define _MUL_UNIT_FAILED_TEST_DATA(sTestGrpName, sTestFnName)  \
(sTestGrpName) ? (sTestGrpName) : "", (sTestGrpName) ? "." : "", sTestFnName

#endif  // MUL_BASE__PRIV__UNIT_CORE_INTERNAL_H_
