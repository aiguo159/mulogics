/*

@file unit_sanity.c

*/

#include "mul/base/unit.h"

#include "mul/base/malloc_fn.h"
#include "mul/base/printf_fn.h"

TEST_SETUP(grp1) {
	mcu_grp_set_flag_by_ptr(MCU_GRP_PTR(), eMulUtContinueOnFail);
}

// Define a "free" test function that can be called in test functions.
// In such functions, may use MCU_TEST_DATA() to get a pointer to test data.
void test_bool(bool bx)
{
	// Do TEST_START() before any test expressions.
	TEST_START(eMulUtFollowGlobalOnFail);

	TEST_EQ(true, bx);

	// Do TEST_END_VOID() or TEST_END() after all test expressions.
	TEST_END_VOID();
}

TEST_FN(grp1, tf1, eMulUtContinueOnFail, {
	int nx = 1;
	TEST_EQ(1, nx);
});

TEST_FN(grp1, tf2, eMulUtStopOn1stFail, {
	int nx = 1;
	TEST_EQ(1, nx);
	nx = 2;
	TEST_EQ(2, nx);
});

TEST_FN(another, af1, eMulUtContinueOnFail, {
	int nx = 1;
	TEST_EQ(1, nx);
	nx = 2;
	TEST_EQ(2, nx);
});

TEST_FN(another, afx, eMulUtContinueOnFail, {
	test_bool(true);
});


TEST_FN(another, afy, eMulUtContinueOnFail, {
	test_bool(true);
	test_bool(false);
});

TEST_FN(grp1, tf3, eMulUtContinueOnFail, {
	int nx = 1;
	TEST_EQ(1, nx);
	nx = 2;
	TEST_EQ(2, nx);
	nx = 3;
	TEST_EQ(3, nx);
});

// Test NE macros.
TEST_FN(grp1, tf_ne, eMulUtContinueOnFail, {
	int nx = 5;
	TEST_NE(nx, 0);
	TEST_NE_M(nx, 10, "nx should not be 10");
});

// Test FALSE macros.
TEST_FN(grp1, tf_false, eMulUtContinueOnFail, {
	int nx = 0;
	TEST_FALSE(nx);
	TEST_FALSE_M(nx, "nx should be falsy");
});

// Test string NE macros.
TEST_FN(grp1, tf_str_ne, eMulUtContinueOnFail, {
	const char *s = "hello";
	TEST_STR_NE(s, "world");
	TEST_STR_NE_M(s, "goodbye", "should not match");
});

// Test memory NE macros.
TEST_FN(grp1, tf_mem_ne, eMulUtContinueOnFail, {
	char a[] = "abc";
	char b[] = "xyz";
	TEST_MEM_NE(a, b, 3);
	TEST_MEM_NE_M(a, b, 3, "buffers differ");
});

// Test array EQ macro.
TEST_FN(grp1, tf_arr_eq, eMulUtContinueOnFail, {
	int a[] = {10, 20, 30};
	int b[] = {10, 20, 30};
	TEST_ARR_EQ(a, b, 3);
});

TEST_SETUP(another) {
	int *ax = (int *)STD_MALLOC(16 * sizeof(int));
	ax[0] = 101;
	ax[1] = 92;
	ax[2] = 280;
	mcu_grp_set_data_n_flag_by_ptr(MCU_GRP_PTR(), ax, eMulUtContinueOnFail);
}

TEST_FN(another, af2, eMulUtContinueOnFail, {
	int *ax = (int *)MCU_TEST_DATA();
	TEST_EQ(101, ax[0]);
	// This should fail.
	TEST_EQ(101, ax[1]);
	TEST_EQ(92, ax[1]);
	TEST_EQ(280, ax[2]);
});

TEST_TEARDOWN(another, grpTestData) {
	STD_FREE(grpTestData);
}
/*
TEST_FN(grp1, tf1, eMulUtContinueOnFail, {
	int nx = 1;
	TEST_EQ(1, nx);
});
*/
