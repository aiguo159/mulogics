/**
@defgroup mulTinyUnit Tiny C Unit Test
@ingroup mulUnit
*/

/**
@file tiny_unit.h

@brief Tiny set of macros for C Unit Test.
Single header file, with no external dependency.

@ingroup mulTinyUnit
*/

#ifndef MUL_BASE_TINY_UNIT_H_
#define MUL_BASE_TINY_UNIT_H_

#ifndef MUL_UT_PRINTF

#ifdef __KERNEL__
#include <linux/printk.h>
#define MUL_UT_PRINTF printk
#else
#include <stdio.h>
#define MUL_UT_PRINTF printf
#endif  // __KERNEL__

#endif  // MUL_UT_PRINTF

#define TEST_PREPARE(flagStopAt1stFail) \
static int _mulTinyUnitTestFailCnt = 0; \
static int _mulTinyUnitTestTotCnt = 0; \
static int _mulTinyUnitStopAt1stFail = flagStopAt1stFail;

#define TEST_EQ_M(expectedVal, testExpression, ...) \
do { ++_mulTinyUnitTestTotCnt; \
if ((expectedVal) != (testExpression)) { ++_mulTinyUnitTestFailCnt;  \
	MUL_UT_PRINTF("@%s:%d: failure:\n", __FILE__, __LINE__);  \
	MUL_UT_PRINTF(__VA_ARGS__); MUL_UT_PRINTF("\n");  \
	if (_mulTinyUnitStopAt1stFail) { DO_TEST_END(); } } } while(0)

#define TEST_EQ(expectedVal, testExpression) \
do { ++_mulTinyUnitTestTotCnt; \
if ((expectedVal) != (testExpression)) { ++_mulTinyUnitTestFailCnt; \
	if (_mulTinyUnitStopAt1stFail) { DO_TEST_END(); } } } while(0)

#define DO_TEST_END() \
if (_mulTinyUnitTestFailCnt != 0) {  \
	MUL_UT_PRINTF("%s: %d out of %d %s failed\n",  \
			__func__, _mulTinyUnitTestFailCnt, _mulTinyUnitTestTotCnt,  \
			((_mulTinyUnitTestTotCnt > 1) ?  \
					"TEST operations" : "TEST operation"));  \
} else {  \
	MUL_UT_PRINTF("%s: %s%d %s passed\n",  \
			__func__, (_mulTinyUnitTestTotCnt > 1 ? "all " : ""),  \
			_mulTinyUnitTestTotCnt,  \
			((_mulTinyUnitTestTotCnt > 1) ?  \
					"TEST operations" : "TEST operation")); }  \
return _mulTinyUnitTestFailCnt;

#define TEST_END() DO_TEST_END()

#endif  // MUL_BASE_TINY_UNIT_H_
