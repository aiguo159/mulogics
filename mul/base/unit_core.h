/**
@defgroup mulUnit Unit Test
@ingroup mulBase

There are 3 sets of unit test facilities in mul.base, with increased
capabilities (and code complexity):
- @ref mulTinyUnit
- @ref mulSimpUnit
- @ref mulUnitMcu

*/

/**
@defgroup mulUnitMcu MCU: Minimalist C Unit test, or Mul's C Unit
@ingroup mulUnit
*/

/**
@file unit_core.h

@brief MCU Part 1: core definitions.

@ingroup mulUnitMcu
*/


#ifndef MUL_BASE_UNIT_CORE_H_
#define MUL_BASE_UNIT_CORE_H_

#include <stdbool.h>
#include <string.h>

#include "mul/base/defs.h"
#include "mul/base/vc_warn.h"

#ifdef __cplusplus
extern "C" {
#else
#endif

typedef enum {
	eMulUtContinueOnFail = 0,
	eMulUtStopOn1stFail = 1,
	eMulUtFollowGlobalOnFail = 2,
} mulUnitTestFailMode_t;

/*
#define eMulUtContinueOnFail 0
#define eMulUtStopOn1stFail 1
#define eMulUtFollowGlobalOnFail 2
*/

/// Test statistics.
typedef struct {
	// total # of TEST operations executed.
	int testExpTotCnt;
	// total # of TEST operation failures.
	int testExpFailCnt;
	// total # of TEST functions run.
	int testFnTotCnt;
	// total # of TEST functions with failures.
	int testFnFailCnt;
} mcuTestStats_t;

#define MUL_UNIT_TEST_STATS_INIT() (mcuTestStats_t){0}

/// Type of function that prints out a message when a TEST operation
///   passes/fails, or when TEST_PASS()/TEST_FAIL() is called.
///@param psFileName: name of file in which TEST_PASS() call is made.
///@param nLineNum: line # at which TEST_PASS() call is made.
///@param psExptName: name of TEST expectation/operation (e.g., TEST_TRUE_M, TEST_EQ).
///@param psTestExp: test expression.
///@param nTestCnt: # of TEST operations done up to this point,
///  TEST_PASS() is not counted as an TEST operation.
///@param nFailCnt: # of TEST failures so far.
///@param psMsgFmt...: message passed to a TEST operation, may be NULL.
typedef void (mcuTestMsgFn_t)(void *pCtxt,
		const char *psFileName, int nLineNum,
		const char *psExptName, const char *psTestExp,
		int nTestCnt, int nFailCnt, const char *psMsgFmt, ...);

/// Type of function which will be called before a test function is run.
///@param psTestFnName: name of the test.
///@param bStopOnFirstFail: flag that will be used to run the test,
///  indicating if to stop test at first failure.
typedef void (mcuPreTestFn_t)(void *pCtxt,
		const char *psGrpName, const char *psTestFnName, int bStopOnFirstFail);

/// Type of function which will be called after a test function is finished.
///@param psTestFnName: name of the test function.
///@param nTestCnt: # of TEST operations done.
///@param nFailCnt: # of TEST failures.
typedef void (mcuPostTestFn_t)(void *pCtxt,
		const char *psGrpName, const char *psTestFnName,
		int nTestCnt, int nFailCnt);

/// Type of function which will be called before test runs.
///  @param bStopOnFirstFail: global flag that will be used to control
///  if to stop test at first failure.
typedef void (mcuPreGlobalFn_t)(void *pCtxt,
		const char *psGrpName, int bStopOnFirstFail);

/// Type of function which will be called after test runs.
/// @param stats: test stats.
typedef void (mcuPostGlobalFn_t)(void *pCtxt,
		const char *psGrpName, const mcuTestStats_t *stats);

/// Type of function which will be called to output name of test that failed.
/// @param psGrpName: name of the test group.
/// @param psTestName: name of the test (function); NULL to indicate the end
///  for the given group.
typedef void (mcuFaileTestOutputFn_t)(void *pCtxt,
		const char *psGrpName, const char *psTestName);

typedef struct {
	mcuTestMsgFn_t *pf_print_pass_msg;
	mcuTestMsgFn_t *pf_print_fail_msg;
	mcuPreTestFn_t  *pf_pre_test;
	mcuPostTestFn_t *pf_post_test;
	mcuPreGlobalFn_t  *pf_pre_global;
	mcuPostGlobalFn_t *pf_post_global;
	mcuFaileTestOutputFn_t *pf_output_failed;
	// Context to pass to the callback functions.
	void *pCtxt;
} mcuTestCallbacks_t;

void mcu_set_callbacks(mcuTestCallbacks_t *pTestCbs);

void mcu_set_callbacks_null(void);
void mcu_set_callbacks_print2stderr(void);

#include "mul/base/_priv/_unit_core_internal.h"

/// Test function with no argument.
typedef int (mcuTestFn_t)(mcuTestGlobalCtxt_t *);

// {

// Test operations

/// Test passes, counted as a TEST operation.
#define TEST_PASS(...)  \
_MCU_TEST_PASS("TEST_PASS", "()", __VA_ARGS__)

/// Test fails, counted as a TEST operation and an TEST failure.
///@param __bStopTest: stop test set if set; this will overwrite global flag.
#define TEST_FAIL(__bStopTest, ...)  \
_MCU_TEST_FAIL(__bStopTest, "TEST_FAIL", "()", __VA_ARGS__)

#define TEST_TRUE(__exp)  \
do { _MCU_TEST_DO("TEST_TRUE", __exp, "is true: " #__exp); } while((void)0, 0)

#define TEST_TRUE_M(__exp, ...)  \
do { _MCU_TEST_DO_M("TEST_TRUE_M", __exp, "is true: " #__exp, __VA_ARGS__); }  \
while((void)0, 0)

#define TEST_FALSE(__exp)  \
do { _MCU_TEST_DO("TEST_FALSE", !(__exp), "is false: " #__exp); }  \
while((void)0, 0)

#define TEST_FALSE_M(__exp, ...)  \
do { _MCU_TEST_DO_M("TEST_FALSE_M", !(__exp), "is false: " #__exp,  \
		__VA_ARGS__); }  \
while((void)0, 0)

#define TEST_EQ(__exp, __val)  \
do { _MCU_TEST_DO("TEST_EQ", ((__exp)==(__val)), #__exp " == " #__val); }  \
while((void)0, 0)

#define TEST_EQ_M(__exp, __val, ...) \
do { _MCU_TEST_DO_M("TEST_EQ",  \
		((__exp)==(__val)), #__exp " == " #__val, __VA_ARGS__); }  \
while((void)0, 0)

#define TEST_NE(__exp, __val) \
do { _MCU_TEST_DO("TEST_NE", ((__exp)!=(__val)), #__exp " != " #__val); }  \
while((void)0, 0)

#define TEST_NE_M(__exp, __val, ...)  \
do { _MCU_TEST_DO_M("TEST_NE_M",  \
		((__exp)!=(__val)), #__exp " != " #__val, __VA_ARGS__);  \
} while((void)0, 0)

#define TEST_STR_EQ(__eqTestS1, __eqTestS2)  \
do { int isEq = (strcmp((const char*)(__eqTestS1),  \
		(const char*)(__eqTestS2)) == 0);  \
	_MCU_TEST_DO("TEST_STR_EQ", isEq, #__eqTestS1 " == " #__eqTestS2);  \
} while((void)0, 0)

#define TEST_STR_EQ_M(__eqTestS1, __eqTestS2, ...)  \
do { int isEq = (strcmp((const char*)(__eqTestS1),  \
		(const char*)(__eqTestS2)) == 0);  \
	_MCU_TEST_DO_M("TEST_STR_EQ", isEq, #__eqTestS1 " == " #__eqTestS2,  \
			__VA_ARGS__);  \
} while((void)0, 0)

#define TEST_STR_NE(__eqTestS1, __eqTestS2)  \
do { int notEq = (strcmp((const char*)(__eqTestS1),  \
		(const char*)(__eqTestS2)) != 0);  \
	_MCU_TEST_DO("TEST_STR_NE", notEq, #__eqTestS1 " != " #__eqTestS2);  \
} while((void)0, 0)

#define TEST_STR_NE_M(__eqTestS1, __eqTestS2, ...) \
do { int notEq = (strcmp((const char*)(__eqTestS1),  \
		(const char*)(__eqTestS2)) != 0);  \
	_MCU_TEST_DO_M("TEST_STR_NE_M", notEq, #__eqTestS1 " != " #__eqTestS2,  \
			__VA_ARGS__);  \
} while((void)0, 0)

#define TEST_MEM_EQ(__memTest_p1, __memTest_p2, __memTestSz) \
do { int isEq = (memcmp(__memTest_p1, __memTest_p2, __memTestSz)==0);  \
	_MCU_TEST_DO("TEST_MEM_EQ", isEq,  \
			"mem_eq(" #__memTest_p1 ", " #__memTest_p2 ", " #__memTestSz ")"); \
} while((void)0, 0)

#define TEST_MEM_EQ_M(__memTest_p1, __memTest_p2, __memTestSz, ...) \
do { int isEq = (memcmp(__memTest_p1, __memTest_p2, __memTestSz)==0);  \
	_MCU_TEST_DO_M("TEST_MEM_EQ_M", isEq,  \
			"mem_eq(" #__memTest_p1 ", " #__memTest_p2 ", " #__memTestSz ")",  \
			__VA_ARGS__);  \
} while((void)0, 0)

#define TEST_MEM_NE(__memTest_p1, __memTest_p2, __memTestSz) \
do { int notEq = (memcmp(__memTest_p1, __memTest_p2, __memTestSz)!=0);  \
	_MCU_TEST_DO("TEST_MEM_NE", notEq,  \
			"mem_ne(" #__memTest_p1 ", " #__memTest_p2 ", " #__memTestSz ")"); \
} while((void)0, 0)

#define TEST_MEM_NE_M(__memTest_p1, __memTest_p2, __memTestSz, ...) \
do { int notEq = (memcmp(__memTest_p1, __memTest_p2, __memTestSz)!=0);  \
	_MCU_TEST_DO_M("TEST_MEM_NE", notEq,  \
			"mem_ne(" #__memTest_p1 ", " #__memTest_p2 ", " #__memTestSz ")",\
			__VA_ARGS__);  \
} while((void)0, 0)

#define TEST_ARR_EQ(__arr_p1, __arr_p2, __arrSz) \
do { unsigned int i;  \
	for (i = 0; (i < __arrSz) && ((__arr_p1)[i] == (__arr_p2)[i]); ++i) {}  \
	int isEq = (i == __arrSz) ? 1 : 0;  \
	_MCU_TEST_DO("TEST_ARR_EQ", isEq,  \
			"arr_eq(" #__arr_p1 ", " #__arr_p2 ", " #__arrSz ")"); \
} while((void)0, 0)


// }

// {
// Define test functions.

/// Use this to access test data (if required) in test function.
/// NULL in free test function.
#define MCU_TEST_DATA()  (_gtl_mulUnitLocalCtxt.pTestData)

/// To define "free" test function: enclose test blocks with TEST_START() and
/// TEST_END(). Access test-context via variable pTestCtxt in test body.
#define TEST_START(__onFailFlag)  \
mcuTestGlobalCtxt_t *____pMcuGlobalTestCtxt_ = NULL;  \
_MCU_TEST_START(NULL, __func__, __onFailFlag, ____pMcuGlobalTestCtxt_)

#define TEST_END() _MCU_TEST_END()

#define TEST_END_VOID() _MCU_DO_TEST_END_NO_RTN()

/// Define a test function with group name __sGrpName and test name __sTestName.
#define TEST_FN(__sGrpName, __sTestName, __onFailFlag, ...)  \
int __sGrpName ## _ ## __sTestName(mcuTestGlobalCtxt_t *_pMcuTestCtxt_) {  \
_MCU_TEST_START(#__sGrpName, #__sTestName, __onFailFlag, _pMcuTestCtxt_);  \
{__VA_ARGS__}  \
_MCU_TEST_END(); }

/// Define a test function with function name __sTestName, no group.
#define TEST_FN_(__sTestName, __onFailFlag, ...)  \
TEST_FN(_grp000, __sTestName, __onFailFlag, __VA_ARGS__)

#define TEST_SEQ(__onFailFlag, ...)  \
TEST_START(__onFailFlag)  \
__VA_ARGS__;  \
_MCU_DO_TEST_END_NO_RTN()

#define TEST_FN_DECL(__sGrpName, __sTestName)  \
	int __sGrpName ## _ ## __sTestName(mcuTestGlobalCtxt_t *_pMcuTestCtxt_)

#define TEST_FN_DECL_PP(__sGrpName, __sTestName)  \
	int ::__sGrpName ## _ ## __sTestName(mcuTestGlobalCtxt_t *_pMcuTestCtxt_)

// }

// {

// Run tests.

/// Set global test flags, optional.
#define TEST_SET_FLAGS(stopAt1stFnFail, stopAt1stEvalFail, printTestPassMsg)  \
_g_mulUnitTestFlags.bStopAt1stFnFail   = stopAt1stFnFail;  \
_g_mulUnitTestFlags.bStopAt1stExpectFail = stopAt1stEvalFail;  \
_g_mulUnitTestFlags.bPrintTestPassMsg  = printTestPassMsg;


/// Global test initialization. Do this before running any tests.
#define TEST_INIT() _MCU_TEST_INIT(NULL, &_g_mulUnitTestStatsDft)

/// Run test of a known function name, usually custom-defined test function
/// without using TEST_FN() family of macros.
#define RUN_TEST_FN(__sTestFnName, ...)  \
do { if (__sTestFnName(__VA_ARGS__) != 0) {  \
		if (_g_mulUnitTestFlags.bStopAt1stFnFail) {  \
			_MCU_ON_TEST_FAIL(NULL, &_g_mulUnitTestStatsDft); }  }  \
} while (0)

/// Run a test defined using TEST_FN() macro.
#define RUN_TEST(__sGrpName, __sTestName)  \
do { if (__sGrpName ## _ ## __sTestName(NULL) != 0) { \
		if (_g_mulUnitTestFlags.bStopAt1stFnFail) {  \
			_MCU_ON_TEST_FAIL(#__sGrpName, &_g_mulUnitTestStatsDft); } }  \
} while (0)

/// Run a test defined via TEST_FN() macro, with test data __pTestData.
#define RUN_TEST_XF(__sGrpName, __sTestName, __pTestData)  \
mcuTestGlobalCtxt_t __mcuTestCtxt_var_##__LINE__;  \
__mcuTestCtxt_var_##__LINE__.pGlobalTestStats = &_g_mulUnitTestStatsDft;  \
__mcuTestCtxt_var_##__LINE__.pTestData = __pTestData;  \
do { if (__sGrpName ## _ ## __sTestName(&__mcuTestCtxt_var_##__LINE__) != 0) { \
		if (_g_mulUnitTestFlags.bStopAt1stFnFail) {  \
			 _MCU_ON_TEST_FAIL(#__sGrpName, &_g_mulUnitTestStatsDft); } }  \
} while (0)

/// Do this after all tests have been run.
#define TEST_DONE() _MCU_TEST_DONE(NULL, &_g_mulUnitTestStatsDft)


// }

///////////////////////

// {
void mcu_pass_msg_null(void *UNUSED_ARG(pCtxt),
		const char *UNUSED_ARG(psFileName), int UNUSED_ARG(nLineNum),
		const char *UNUSED_ARG(psAssertName),
		const char *UNUSED_ARG(psTestAsStr),
		int UNUSED_ARG(nTestCnt), int UNUSED_ARG(nFailCnt),
		const char *UNUSED_ARG(psMsgFmt), ...);

void mcu_fail_msg_null(void *UNUSED_ARG(pCtxt),
		const char *UNUSED_ARG(psFileName), int UNUSED_ARG(nLineNum),
		const char *UNUSED_ARG(psAssertName),
		const char *UNUSED_ARG(psTestAsStr),
		int UNUSED_ARG(nTestCnt), int UNUSED_ARG(nFailCnt),
		const char *UNUSED_ARG(psMsgFmt), ...);

void mcu_pre_test_cb_null(void *UNUSED_ARG(pCtxt),
		const char *UNUSED_ARG(psGrpName), const char *UNUSED_ARG(psTestName),
		int UNUSED_ARG(bStopAtFirstFail));

void mcu_post_test_cb_null(void *UNUSED_ARG(pCtxt),
		const char *UNUSED_ARG(psGrpName), const char *UNUSED_ARG(psTestName),
		int UNUSED_ARG(nTestExpCnt), int UNUSED_ARG(nFailExpCnt));

void mcu_pre_global_cb_null(void* UNUSED_ARG(pCtxt),
		const char *UNUSED_ARG(psMsg), int UNUSED_ARG(bStopGroupAtFirstFail));

void mcu_post_global_cb_null(void* UNUSED_ARG(pCtxt),
		const char *UNUSED_ARG(psMsg), const mcuTestStats_t *UNUSED_ARG(stats));

void mcu_failed_test_cb_null(void* UNUSED_ARG(pCtxt),
		const char *UNUSED_ARG(psGrpName), const char *UNUSED_ARG(psFnName));

void mcu_pass_msg_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psFileName, int nLineNum,
		const char *psTestName, const char *psTestExp,
		int nTestCnt, int nFailCnt,
		const char *psMsgFmt, ...);

void mcu_fail_msg_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psFileName, int nLineNum,
		const char *psTestName, const char *psTestExp,
		int nTestCnt, int nFailCnt,
		const char *psMsgFmt, ...);

void mcu_pre_test_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psGrpName, const char *psTestFnName, int bStopOnFirstFail);

void mcu_post_test_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psGrpName, const char *psTestFnName,
		int nTestCnt, int nFailCnt);

void mcu_pre_global_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psGrpName, int bStopGroupAtFirstFail);

void mcu_post_global_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psGrpName, const mcuTestStats_t *stats);

void mcu_failed_test_print_conole(void *UNUSED_ARG(pCtxt),
		const char *psGrpName, const char *psFnName);

// }

// {

#ifndef __KERNEL__

void mcu_pass_msg_to_file(void *pFile,
		const char *psFileName, int nLineNum,
		const char *psTestName, const char *psTestExp,
		int nTestCnt, int nFailCnt,
		const char *psMsgFmt, ...);

void mcu_fail_msg_to_file(void *pFile,
		const char *psFileName, int nLineNum,
		const char *psTestName, const char *psTestExp,
		int nTestCnt, int nFailCnt,
		const char *psMsgFmt, ...);

void mcu_pre_test_to_file(void *pFile,
		const char *psGrpName, const char *psTestFnName, int bStopOnFirstFail);

void mcu_post_test_to_file(void *pFile,
		const char *psGrpName, const char *psTestFnName,  \
		int nTestExpCnt, int nFailExpCnt);

void mcu_pre_global_to_file(void *pFile,
		const char *psGrpName, int bStopGroupAtFirstFail);

void mcu_post_global_to_file(void* pFile,
		const char *psGrpName, const mcuTestStats_t *stats);

void mcu_failed_test_print_to_file(void *pCtxt,
		const char *psGrpName, const char *psFnName);

#endif  // #ifndef __KERNEL__

// }

#ifdef __cplusplus
}  // extern "C"
#endif

// C4611: interaction between 'function' and C++ object destruction is
// non-portable
VC_WARN_DISABLE(4611)

#endif // MUL_BASE_UNIT_CORE_H_
