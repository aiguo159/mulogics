/**
@defgroup mulSimpUnit Simple C Unit Test
@ingroup mulUnit
*/

/**
@file simp_unit.h

@brief Simple C Unit Test: single header file, no external dependency.
See simp_unit_sanity.c for examples of how to use it.

@see simp_unit_sanity.c

@ingroup mulSimpUnit
*/

#ifndef MUL_BASE_SIMP_UNIT_H_
#define MUL_BASE_SIMP_UNIT_H_

#ifndef MUL_UT_PRINTF

#ifdef __KERNEL__
#include <linux/printk.h>
#include <linux/string.h>
#define MUL_UT_PRINTF printk
#else
#include <stdio.h>
#include <string.h>
#define MUL_UT_PRINTF printf
#endif  // __KERNEL__

#endif  // MUL_UT_PRINTF

#define TEST_PREPARE(flagStopAt1stFail) \
static int _g_mulSimpUnitTestExpFailCnt = 0; \
static int _g_mulSimpUnitTestExpTotCnt = 0; \
static int _g_mulSimpUnitTestFnFailCnt = 0; \
static int _g_mulSimpUnitTestFnTotCnt = 0; \
static int _g_mulSimpUnitStopAt1stFail = flagStopAt1stFail;

#define TEST_START(flagStopAt1stFail) \
int _simpUnitTestExpFailCnt = 0; \
int _simpUnitTestExpTotCnt  = 0; \
int _simpUnitStopAt1stFail  = flagStopAt1stFail;

#define _TEST_EVAL_M_(testEvalExp, testExpAsStr, ...) \
do { ++_simpUnitTestExpTotCnt;  \
if (!(testEvalExp)) { ++_simpUnitTestExpFailCnt;  \
	MUL_UT_PRINTF("failure @%s:%d: %s\n    ",  \
			__FILE__, __LINE__, testExpAsStr);  \
	MUL_UT_PRINTF(__VA_ARGS__);  MUL_UT_PRINTF("\n");  \
	if (_simpUnitStopAt1stFail) {  \
		goto __func__##_simp_unit_test_end; } } } while(0)

#define _TEST_EVAL_(testEvalExp, testExpAsStr) \
do { ++_simpUnitTestExpTotCnt;  \
if (!(testEvalExp)) { ++_simpUnitTestExpFailCnt;  \
	MUL_UT_PRINTF("failure @%s:%d: %s\n", __FILE__, __LINE__, testExpAsStr);  \
	if (_simpUnitStopAt1stFail) {  \
		goto __func__##_simp_unit_test_end; } } } while(0)

// No-op. Use this to keep compiler happy in empty test functions,
// or to indicate a test expectation is intentionally not evaluated.
#define TEST_PASS(...)  \
if (0 && _simpUnitStopAt1stFail) { goto __func__##_simp_unit_test_end; }

#define TEST_TRUE_M(testExpression, ...)  \
_TEST_EVAL_M_(testExpression, "not true: " #testExpression, __VA_ARGS__)

#define TEST_TRUE(testExpression)  \
_TEST_EVAL_(testExpression, "not true: " #testExpression)

#define TEST_EQ_M(expectedVal, testExpression, ...)  \
_TEST_EVAL_M_((expectedVal) == (testExpression),  \
		#expectedVal " != " #testExpression, \
		__VA_ARGS__)

#define TEST_EQ(expectedVal, testExpression)  \
_TEST_EVAL_((expectedVal) == (testExpression),  \
		#expectedVal " != " #testExpression)

#define TEST_NE_M(expectedVal, testExpression, ...)  \
_TEST_EVAL_M_((expectedVal) != (testExpression),  \
		#expectedVal " == " #testExpression,  \
		__VA_ARGS__)

#define TEST_NE(expectedVal, testExpression)  \
_TEST_EVAL_((expectedVal) != (testExpression),  \
		#expectedVal " == " #testExpression)

#define TEST_PTR_EQ_M(expectedVal, testExpression, ...)  \
_TEST_EVAL_M_((void*)(expectedVal) == (void*)(testExpression),  \
		#expectedVal " != " #testExpression, __VA_ARGS__)

#define TEST_PTR_EQ(expectedVal, testExpression)  \
_TEST_EVAL_((void*)(expectedVal) == (void*)(testExpression),  \
		#expectedVal " != " #testExpression)

#define TEST_STR_EQ(testStr0, testStr1)  \
_TEST_EVAL_(0 == strcmp(testStr0, testStr1), #testStr1 "!=" #testStr0)

#define TEST_STR_EQ_M(testStr0, testStr1, ...)  \
_TEST_EVAL_M_(0 == strcmp(testStr0, testStr1), #testStr1 "!=" #testStr0,  \
		__VA_ARGS__)

#define TEST_MEM_EQ(testPtr0, testPtr1, memSz)  \
_TEST_EVAL_(0 == memcmp(testPtr0, testPtr1, memSz),  \
		"memory content not the same: " #memSz " bytes @" #testPtr0  \
		" vs @" #testPtr1)

#define TEST_MEM_EQ_M(testPtr0, testPtr1, memSz, ...)  \
_TEST_EVAL_M_(0 == memcmp(testPtr0, testPtr1, memSz),  \
		"memory content not the same: " #memSz " bytes @" #testPtr0  \
		" vs @" #testPtr1, __VA_ARGS__)

/// Stop subsequent tests if enclosed test fails.
#define STOP_IF_FAIL(...)  \
do { int testStopFlag = _g_mulSimpUnitStopAt1stFail; __VA_ARGS__;  \
	_g_mulSimpUnitStopAt1stFail = testStopFlag; } while (0)

#define TEST_END() \
__func__##_simp_unit_test_end:  \
_g_mulSimpUnitTestExpTotCnt  += _simpUnitTestExpTotCnt;  \
_g_mulSimpUnitTestExpFailCnt += _simpUnitTestExpFailCnt;  \
if (_simpUnitTestExpFailCnt != 0) {  \
	MUL_UT_PRINTF("[  FAILED ] %s: %d out of %d %s failed\n\n",  __func__, \
			_simpUnitTestExpFailCnt, _simpUnitTestExpTotCnt,  \
			( (_simpUnitTestExpTotCnt > 1)  \
					? "test expectations" : "test expectation"));  \
} else {  \
	MUL_UT_PRINTF("[      OK ] %s: %s%d %s passed\n\n",  __func__,  \
			(_simpUnitTestExpTotCnt > 1 ? "all " : ""),  \
			_simpUnitTestExpTotCnt,  \
			( (_simpUnitTestExpTotCnt > 1)  \
					? "test expectations" : "test expectation")); }  \
return _simpUnitTestExpFailCnt;

#define TEST_FN(funcName, ...)  \
int funcName(int t_flag) {  \
TEST_START(t_flag);  {__VA_ARGS__} TEST_END(); }

#define RUN_TEST(funcName, flagStopAt1stFail)  \
do { MUL_UT_PRINTF("[ RUN     ] " #funcName ": %s\n",  \
		flagStopAt1stFail ? "stop at 1st failure" : "continue at failure");  \
	++_g_mulSimpUnitTestFnTotCnt;  \
	if (funcName(flagStopAt1stFail) != 0) {  \
		++_g_mulSimpUnitTestFnFailCnt;  \
		if (_g_mulSimpUnitStopAt1stFail) {  \
			goto __func__##_simp_unit_test_done; }  } \
} while (0)

#define TEST_XF(funcName, pCtxt, ...)  \
int funcName(int t_flag, void *pCtxt) {  \
TEST_START(t_flag);  {__VA_ARGS__} TEST_END(); }

#define RUN_TEST_XF(funcName, flagStopAt1stFail, pCtxt)  \
do { MUL_UT_PRINTF("[ RUN     ] " #funcName ": %s\n",  \
			flagStopAt1stFail ? "stop at 1st failure"  \
					: "continue at failure");  \
	++_g_mulSimpUnitTestFnTotCnt;  \
	if (funcName(flagStopAt1stFail, pCtxt) != 0) {  \
		++_g_mulSimpUnitTestFnFailCnt;  \
		if (_g_mulSimpUnitStopAt1stFail) {  \
			goto __func__##_simp_unit_test_done; } }  \
} while (0)

#define TEST_DONE() \
__func__##_simp_unit_test_done:  \
if (_g_mulSimpUnitTestExpFailCnt != 0) {  \
	MUL_UT_PRINTF("[ Summary ] %s: %d out of %d %s failed\n", __func__,  \
			_g_mulSimpUnitTestExpFailCnt, _g_mulSimpUnitTestExpTotCnt, \
			( (_g_mulSimpUnitTestExpTotCnt > 1)  \
					? "test expectations" : "test expectation"));  \
} else {  \
	MUL_UT_PRINTF("[ Summary ] %s: %s%d %s passed\n", __func__,  \
			(_g_mulSimpUnitTestExpTotCnt > 1 ? "all " : ""),  \
			_g_mulSimpUnitTestExpTotCnt,  \
			( (_g_mulSimpUnitTestExpTotCnt > 1)  \
					? "test expectations" : "test expectation")); }  \
if (_g_mulSimpUnitTestFnFailCnt > 0) {  \
	MUL_UT_PRINTF("[  FAILED ] %d test%c\n", _g_mulSimpUnitTestFnFailCnt,  \
			_g_mulSimpUnitTestFnFailCnt > 1 ? 's' : ' '); }  \
int success = _g_mulSimpUnitTestFnTotCnt - _g_mulSimpUnitTestFnFailCnt;  \
if (success > 0) {  \
	MUL_UT_PRINTF("[  PASSED ] %d test%c\n", success,  \
			success > 1 ? 's' : ' '); }  \
return (0 - _g_mulSimpUnitTestFnFailCnt);


#define eMulUtContinueOnFail 0
#define eMulUtStopOn1stFail 1

#define MUL_UT_CLR_COUNTERS()  \
do { _g_mulSimpUnitTestExpFailCnt = 0; _g_mulSimpUnitTestExpTotCnt = 0; \
_g_mulSimpUnitTestFnTotCnt = 0; _g_mulSimpUnitTestFnFailCnt = 0;  \
} while(0)

#define MUL_UT_SET_STOP_ON_FAIL(flagStopAt1stFail)  \
do { _g_mulSimpUnitStopAt1stFail = flagStopAt1stFail; } while(0)

#endif  // MUL_BASE_SIMP_UNIT_H_
