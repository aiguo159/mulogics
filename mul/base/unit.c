/*

@file unit.c

*/

#include "mul/base/unit.h"

#include "mul/base/malloc_fn.h"

static GLOBAL_VAR mulMemAllocator_t *_mulTestGrpMemAlloc = &g_mulStdMemAllocator;

static GLOBAL_VAR mulTestGroupEntry_t *_mulTestGroupHead = NULL;
static GLOBAL_VAR mulTestGroupEntry_t *_mulTestGroupTail = NULL;

static GLOBAL_VAR mulTestFnEntry_t *_mulTestFnLast = NULL;

#define _MAX_TEST_GROUP_NAME_LEN_MAX 128

mulMemAllocator_t *mcu_test_group_set_malloc(mulMemAllocator_t *ma)
{
	mulMemAllocator_t *oldMa = _mulTestGrpMemAlloc;
	_mulTestGrpMemAlloc = ma;
	return oldMa;
}

static inline mulTestGroupEntry_t *_mcu_test_group_find(const char *name)
{
	mulTestGroupEntry_t *px = _mulTestGroupHead;
	while (px) {
		if (strncmp(name, px->psGroupName, _MAX_TEST_GROUP_NAME_LEN_MAX) == 0) {
			return px;
		}
		px = px->pNextGroup;
	}
	return NULL;
}

static void _mcu_test_group_add_to(
		mulTestGroupEntry_t *grp, mulTestFnEntry_t *tfe)
{
	if (grp->pTestTail) {
		grp->pTestTail->pNextInGroup = tfe;
		grp->pTestTail = tfe;
	} else {
		grp->pTestTail = tfe;
		grp->pTestHead = tfe;
	}
}

static mulTestGroupEntry_t *_mcu_test_group_get(const char *name)
{
	mulTestGroupEntry_t *px = _mcu_test_group_find(name);
	if (!px) {
		px = _mulTestGrpMemAlloc->fn_malloc(
				_mulTestGrpMemAlloc->pCtxt, sizeof(mulTestGroupEntry_t));
		if (px) {
			px->pNextGroup = NULL;
			px->psGroupName = name;
			px->onFailFlag = eMulUtFollowGlobalOnFail;
			px->nTestCnt = 0;
			px->pTestHead = NULL;
			px->pTestTail = NULL;
			px->pTestData = NULL;
			px->fn_test_setup = NULL;
			px->fn_test_teardown = NULL;
			if (_mulTestGroupTail) {
				_mulTestGroupTail->pNextGroup = px;
				_mulTestGroupTail = px;
			} else {
				_mulTestGroupHead = px;
				_mulTestGroupTail = px;
			}
		} else {
			MUL_PRINTF("%s: failed to allocate memory for group %s, abort\n",
					__func__, name);
			abort();
		}
	}
	return px;
}

void _mcu_test_add_new_fn(mulTestFnEntry_t *tfe, const char *grpName)
{
	mulTestGroupEntry_t *px = _mcu_test_group_get(grpName);
	//MUL_PRINTF("%s: %s, %s: %p\n", __func__, tfe->psTestName, grpName, px);
	if (px) {
		_mcu_test_group_add_to(px, tfe);
		++px->nTestCnt;
		if (_mulTestFnLast) {
			_mulTestFnLast->pNextInOrder = tfe;
		}
		_mulTestFnLast = tfe;
	}
}

bool mcu_grp_set_flag_by_ptr(void *grpPtr, int onFailFlag)
{
	mulTestGroupEntry_t *px = (mulTestGroupEntry_t *)grpPtr;
	if (px) {
		px->onFailFlag = onFailFlag;
		return true;
	}
	return false;
}

bool mcu_grp_set_data_n_flag_by_ptr(void *grpPtr, void *pData, int onFailFlag)
{
	mulTestGroupEntry_t *px = (mulTestGroupEntry_t *)grpPtr;
	if (px) {
		px->pTestData = pData;
		px->onFailFlag = onFailFlag;
		return true;
	}
	return false;
}


bool mcu_grp_set_flag_by_name(const char *grpName, int onFailFlag)
{
	mulTestGroupEntry_t *px = _mcu_test_group_find(grpName);
	return mcu_grp_set_flag_by_ptr(px, onFailFlag);
}

bool mcu_grp_set_data_n_flag_by_name(
		const char *grpName, void *pData, int onFailFlag)
{
	mulTestGroupEntry_t *px = _mcu_test_group_find(grpName);
	return mcu_grp_set_data_n_flag_by_ptr(px, pData, onFailFlag);
}


void _mcu_test_group_add_setup(mcuTestSetupFn_t *setup_fn, const char *grpName)
{
	mulTestGroupEntry_t *px = _mcu_test_group_get(grpName);
	if (px) {
		px->fn_test_setup = setup_fn;
	}
}

void _mcu_test_group_add_teardown(
		mcuTestTeardownFn_t *teardown_fn, const char *grpName)
{
	mulTestGroupEntry_t *px = _mcu_test_group_get(grpName);
	if (px) {
		px->fn_test_teardown = teardown_fn;
	}
}

static void mcu_test_free_all_grps(void)
{
	mulTestGroupEntry_t *pg = _mulTestGroupHead;
	while (pg) {
		//MUL_PRINTF("%s: free %p\n", __func__, pg);
		mulTestGroupEntry_t *px = pg->pNextGroup;
		_mulTestGrpMemAlloc->fn_free(_mulTestGrpMemAlloc->pCtxt, pg);
		pg = px;
	}
	_mulTestGroupHead = NULL;
	_mulTestGroupTail = NULL;
}

#define _MCU_PRNT_FN_ID "    "
static void _mcu_print_test_group_info(const mulTestGroupEntry_t *pg,
		void *pCtxt, mulExtPrintfFn_t *pf)
{
	pf(pCtxt, "test group %s (%d): %p/%p/%p/%d\n", pg->psGroupName,
			pg->nTestCnt, pg->fn_test_setup, pg->fn_test_teardown,
			pg->pTestData, pg->onFailFlag);
	const mulTestFnEntry_t *pt = pg->pTestHead;
	while (pt) {
		pf(pCtxt, "%s%s\n", _MCU_PRNT_FN_ID, pt->psTestName);
		pt = pt->pNextInGroup;
	}
}
void mcu_print_test_info(void *pCtxt, mulExtPrintfFn_t *pf)
{
	const mulTestGroupEntry_t *pg = _mulTestGroupHead;
	while (pg) {
		_mcu_print_test_group_info(pg, pCtxt, pf);
		pg = pg->pNextGroup;
	}
}

DESTRUCTOR(_mcu_test_free_all_grps)
{
	mcu_test_free_all_grps();
}

int _mcu_run_test_group(mulTestGroupEntry_t *pGrp)
{
	if (pGrp->fn_test_setup) {
		pGrp->fn_test_setup(pGrp);
	}

	mcuTestStats_t tStats = {0};
	_MCU_TEST_INIT(pGrp->psGroupName, &tStats);

	mcuTestGlobalCtxt_t testCtxt;
	testCtxt.pTestStats = &tStats;
	testCtxt.pTestData = pGrp->pTestData;

	mulTestFnEntry_t *pt = pGrp->pTestHead;
	while (pt) {
		int nRtn = ((mcuTestFn_t*)(pt->test_fn))(&testCtxt);
		pt->nExpFailCnt = nRtn;

		if ((nRtn != 0) && _g_mulUnitTestFlags.bStopAt1stFnFail) {
			break;
		}
		pt = pt->pNextInGroup;
	}

	if (pGrp->fn_test_teardown) {
		pGrp->fn_test_teardown(pGrp->pTestData);
	}

	_g_mulUnitCallbacks->pf_post_global(_g_mulUnitCallbacks->pCtxt,
			pGrp->psGroupName, &tStats);

	if (tStats.testFnFailCnt > 0) {
		mulTestFnEntry_t *pt = pGrp->pTestHead;
		while (pt) {
			if (pt->nExpFailCnt > 0) {
				_g_mulUnitCallbacks->pf_output_failed(
						_g_mulUnitCallbacks->pCtxt,
						pGrp->psGroupName, pt->psTestName);
			}
			pt = pt->pNextInGroup;
		}
		_g_mulUnitCallbacks->pf_output_failed(_g_mulUnitCallbacks->pCtxt,
					pGrp->psGroupName, NULL);
	}

	return tStats.testFnFailCnt;
}

int mcu_run_test_group(const char *grpName)
{
	mulTestGroupEntry_t *px = _mcu_test_group_find(grpName);
	if (px) {
		return _mcu_run_test_group(px);
	}
	return 0;
}

static GLOBAL_VAR mulTestRunnerFn_t *_g_mulUnitCustomRunner = NULL;

// @todo: chain of custom runners
void _mcu_add_custom_runner(mulTestRunnerFn_t *rf)
{
	_g_mulUnitCustomRunner = rf;
}

// Limitation: test groups are run sequentially.
// @tod: update global stats to use atomics; add parallel run support.
int mcu_run_all_tests(void)
{
	int nFailed = 0;
	mulTestGroupEntry_t *pg = _mulTestGroupHead;
	while (pg) {
		if (_mcu_run_test_group(pg) > 0) {
			++nFailed;
		}
		pg = pg->pNextGroup;
	}

	if (_g_mulUnitCustomRunner) { _g_mulUnitCustomRunner(); }

	return nFailed;
}
