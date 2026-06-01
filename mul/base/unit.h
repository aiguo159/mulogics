/**
@file unit.h

@brief MCU Part 2: groups & test setup/teardown.

@ingroup mulUnitMcu
*/

#ifndef MUL_BASE_UNIT_H_
#define MUL_BASE_UNIT_H_

#include "mul/base/printf_types.h"
#include "mul/base/unit_core.h"

/// Type of test-runner-function: a function that runs a series of test functions.
typedef int (mulTestRunnerFn_t)(void);

// Undefine TEST_FN to allow re-definition with added functionality.
#undef TEST_FN

#include "mul/base/_priv/_unit_internal.h"

/// Defines a test function with group name sGrpName and function name sFnName.
/// Overrides TEST_FN() from unit_core.h.
#define TEST_FN(__sGrpName, __sFnName, __onFailFlag, ...)  \
	_MCU_TEST_FN(__sGrpName, __sFnName, __onFailFlag, __VA_ARGS__)

/// Defines a test setup function for test group __sGrpName that should be
///   called before running tests of the group.
/// Inside the function, use macro MCU_GRP_PTR() to get a pointer that can be
/// used to set test flags and/or attach test data pointer (for tests that
/// require additional data).
#define TEST_SETUP(__sGrpName) _MCU_TEST_SETUP(__sGrpName)

/// Defines a test teardown function for test group __sGrpName that should be
///   called after having run tests of the group.
/// @param grpTestData: test context pointer that was attached in TEST_SETUP().
#define TEST_TEARDOWN(__sGrpName, grpTestData)  \
	_MCU_TEST_TEARDOWN(__sGrpName, grpTestData)


#define TEST_RUNNER(__runner_fn_name,  __stopAt1stFnFail,  \
		__stopAt1stEvalFail, __printTestPassMsg, ...) \
int __runner_fn_name(void) {  \
	TEST_SET_FLAGS(__stopAt1stFnFail, __stopAt1stEvalFail, __printTestPassMsg);\
	TEST_INIT();  \
	__VA_ARGS__;  \
	TEST_DONE();  \
}

/// In addition to automatically run all tests defined by TEST_FN, also
/// runs the given test runner. Only a single custom runner is supported now.
// @todo: chain of custom runners;
#define MCU_ADD_CUSTOM_RUNNER(__fn)  \
CONSTRUCTOR(_mcu_add_custom_runner_ ## __fn) {  \
	_mcu_add_custom_runner(__fn); \
}

#ifdef __cplusplus
extern "C" {
#endif

/// Sets onFailFlag for test group pointed to by grpPtr.
/// @return true if grpPtr is not NULL (and flag is set), false otherwise.
bool mcu_grp_set_flag_by_ptr(void *grpPtr, int onFailFlag);

/// Attaches data porinter pData & sets onFailFlag for test group pointed to by grpPtr.
/// @return true if grpPtr is not NULL (and data & flag are set), false otherwise.
bool mcu_grp_set_data_n_flag_by_ptr(void *grpPtr, void *pData, int onFailFlag);

/// Sets onFailFlag for test group named grpName.
/// @return true if grpName is found (and flag is set), false otherwise.
bool mcu_grp_set_flag_by_name(const char *grpName, int onFailFlag);

/// Attaches data porinter pData & sets onFailFlag for test group pointed to by grpPtr.
/// @return true if grpName is found (and data & flag are set), false otherwise.
bool mcu_grp_set_data_n_flag_by_name(const char *grpName, void *pData, int onFailFlag);

/// Prints info about all test groups and test functions, using given
/// print context pCtxt and print function pf.
void mcu_print_test_info(void *pCtxt, mulExtPrintfFn_t *pf);

/// Runs all tests from test group named grpName.
int mcu_run_test_group(const char *grpName);

/// Runs all tests.
int mcu_run_all_tests(void);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // MUL_BASE_UNIT_H_
