/*
@file _unit_internal.h

*/

#ifndef MUL_BASE__PRIV__UNIT_INTERNAL_H_
#define MUL_BASE__PRIV__UNIT_INTERNAL_H_

// included in log.hpp within namespace mul.
#ifndef MUL_BASE_UNIT_H_
#error "This header file is for inclusion in unit.h, must not be used outside of that."
#endif

#include "mul/base/constructor.h"

/// Type of test setup function.
typedef void (mcuTestSetupFn_t)(void*);

/// Type of test teardown function.
typedef void (mcuTestTeardownFn_t)(void*);

typedef struct _mulTestFnEntry {
	struct _mulTestFnEntry *pNextInOrder;
	struct _mulTestFnEntry *pNextInGroup;
	mcuTestFn_t *test_fn;
	mulUnitTestFailMode_t onFailFlag;
	const char *psTestName;
	int nExpFailCnt;
} mulTestFnEntry_t;

typedef struct _mulTestGroupEntry {
	struct _mulTestGroupEntry *pNextGroup;
	const char *psGroupName;
	mulUnitTestFailMode_t onFailFlag;
	int nTestCnt;
	mulTestFnEntry_t *pTestHead;
	mulTestFnEntry_t *pTestTail;
	void *pTestData;
	mcuTestSetupFn_t *fn_test_setup;
	mcuTestTeardownFn_t *fn_test_teardown;
} mulTestGroupEntry_t;

#ifdef __cplusplus
extern "C" {
#endif

extern void _mcu_test_add_new_fn(mulTestFnEntry_t *tfe, const char *grpName);

extern void _mcu_test_group_add_setup(
		mcuTestSetupFn_t *setup_fn, const char *grpName);

extern void _mcu_test_group_add_teardown(
		mcuTestTeardownFn_t *teardown_fn, const char *grpName);

void _mcu_add_custom_runner(mulTestRunnerFn_t *rf);

#ifdef __cplusplus
}
#endif

// Defines a test function with group name sGrpName and function name sFnName.
#define _MCU_TEST_FN(tkGrpName, tkFnName, failFlag, ...)  \
int tkGrpName ## _ ## tkFnName(mcuTestGlobalCtxt_t *_pMcuTestCtxt_) {  \
	_MCU_TEST_START(#tkGrpName, #tkFnName, failFlag, _pMcuTestCtxt_); \
	{__VA_ARGS__}  \
	_MCU_TEST_END();  \
}  \
static mulTestFnEntry_t _mcuTestFnEnt_##tkGrpName ## _ ## tkFnName = {  \
	.pNextInOrder = NULL,  \
	.pNextInGroup = NULL,  \
	.test_fn = tkGrpName ## _ ## tkFnName,  \
	.onFailFlag = failFlag,  \
	.psTestName = #tkFnName  \
};  \
CONSTRUCTOR(_mcu_test_group_add_##tkGrpName ## _ ## tkFnName) {  \
	_mcu_test_add_new_fn(&_mcuTestFnEnt_##tkGrpName ## _ ## tkFnName,  \
			#tkGrpName); \
}

#define MCU_GRP_PTR() ((mulTestGroupEntry_t*)pMcuTestThisGrp)

#define _MCU_TEST_SETUP(tkGrpName)  \
static void _mcu_test_setup_ ## tkGrpName(void *pMcuTestThisGrp);  \
CONSTRUCTOR(_mcu_test_group_add_setup_for_ ## tkGrpName)  {  \
	_mcu_test_group_add_setup(_mcu_test_setup_ ## tkGrpName,  \
	#tkGrpName);  \
}  \
static void _mcu_test_setup_ ## tkGrpName(void *pMcuTestThisGrp)

#define _MCU_TEST_TEARDOWN(tkGrpName, grpTestData)  \
static void _mcu_test_teardown_ ## tkGrpName(void*);  \
CONSTRUCTOR(_mcu_test_group_add_teardown_for_ ## tkGrpName)  {  \
	_mcu_test_group_add_teardown(_mcu_test_teardown_ ## tkGrpName,  \
	#tkGrpName);  \
}  \
static void _mcu_test_teardown_ ## tkGrpName(void *grpTestData)

#endif  // MUL_BASE__PRIV__UNIT_INTERNAL_H_
