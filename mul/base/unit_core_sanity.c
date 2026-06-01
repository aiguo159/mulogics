/*
unit_sanity.c

*/

#include "mul/base/unit_core.h"

#include "mul/base/ku_main.h"

void f0(void)
{
	// Use TEST_SEQ() to create a series of tests in a free function which
	// can be "freely" invoked or via RUN_TEST_FN().
	// There can be *only* one TEST_SEQ() in a function.
	TEST_SEQ(eMulUtFollowGlobalOnFail,
		TEST_TRUE(true);
		TEST_TRUE(false);
	);
}

int fx(void)
{
	// Or use TEST_START() and TEST_END() to wrap around a series of tests
	// in a "free" function, which can be "freely" invoked or via RUN_TEST_FN().
	// There can be *only* one pair of TEST_START() and TEST_END() in a function.
	TEST_START(eMulUtFollowGlobalOnFail);

	// Only 2 of the tests will be run, due to global flag stopAt1stEvalFail
	// set to true, and here we have set eMulUtFollowGlobalOnFail.
	TEST_TRUE(true);
	TEST_TRUE(false);
	TEST_TRUE(true);

	TEST_END();
}

void f2x(void)
{
	TEST_SEQ(eMulUtFollowGlobalOnFail,
		TEST_TRUE(true);
		TEST_TRUE(true);
	);
}

// Use TEST_FN() to create a test function with group and function name,
// it can invoked using RUN_TEST().
TEST_FN(sanity, fy, eMulUtContinueOnFail,
	int nx = 5;
	TEST_TRUE(nx == 5);
	TEST_TRUE(nx > 7);
	TEST_TRUE_M(nx == 5, "nx should be 5");
	TEST_TRUE_M(nx > 7, "nx should be > 7, but got %d", nx);
	TEST_EQ_M(6, nx, "of course this failed");
	TEST_PASS("good-test");
	TEST_TRUE(nx == 5);
	TEST_EQ_M(6, nx, "this fails as expected");

	// TEST_FALSE tests
	TEST_FALSE(nx == 0);           // passes: nx is 5, not 0
	TEST_FALSE(nx == 5);           // fails: nx is indeed 5
	TEST_FALSE_M(nx == 0, "nx should not be 0");
	TEST_FALSE_M(nx == 5, "nx should not be 5, but it is");

	// TEST_FAIL test (with bStopTest = false to continue)
	TEST_FAIL(false, "intentional fail for testing TEST_FAIL");

	// TEST_NE tests
	TEST_NE(nx, 0);                // passes: 5 != 0
	TEST_NE(nx, 5);                // fails: 5 == 5
	TEST_NE_M(nx, 0, "nx != 0");
	TEST_NE_M(nx, 5, "expected nx != 5, but got %d", nx);

	const char s0[] = "test";
	TEST_STR_EQ(s0, "test");
	TEST_STR_EQ_M(s0, "test", "impossible!");
	TEST_STR_EQ_M(s0, "tesg", "of course this fails");

	// TEST_STR_NE tests
	TEST_STR_NE(s0, "other");      // passes: "test" != "other"
	TEST_STR_NE(s0, "test");       // fails: "test" == "test"
	TEST_STR_NE_M(s0, "other", "strings should differ");
	TEST_STR_NE_M(s0, "test", "expected different strings");

	char s1[] = "test";
	TEST_MEM_EQ(s0, s1, 4);
	TEST_MEM_EQ_M(s0, s1, 4, "impossible");
	s1[2] = 'k';
	TEST_MEM_EQ(s0, s1, 4);
	TEST_MEM_EQ_M(s0, s1, 4, "as expected");

	// TEST_MEM_NE tests
	TEST_MEM_NE(s0, s1, 4);        // passes: "test" != "tekt"
	s1[2] = 's';                   // s1 = "test" again
	TEST_MEM_NE(s0, s1, 4);        // fails: memory is equal
	TEST_MEM_NE_M(s0, "xxxx", 4, "should differ from xxxx");
	TEST_MEM_NE_M(s0, s1, 4, "expected memory to differ");

	// TEST_ARR_EQ tests
	int arr1[] = {1, 2, 3, 4};
	int arr2[] = {1, 2, 3, 4};
	int arr3[] = {1, 2, 9, 4};
	TEST_ARR_EQ(arr1, arr2, 4);    // passes: arrays equal
	TEST_ARR_EQ(arr1, arr3, 4);    // fails: arr1[2] != arr3[2]
);

KU_MAIN({
	// Setup global flags.
	TEST_SET_FLAGS(false, true, false);
	// Init test counters.
	TEST_INIT();

	// A "free" test function.
	f0();

	// Aother "free" test function.
	fx();

	TEST_SET_FLAGS(false, false, true);
	// Stop flag set to false, all 3 tests in fx() will be run.
	// Run a "free" test function.
	RUN_TEST_FN(fx);

	// This test function will pass.
	f2x();

	TEST_SET_FLAGS(false, true, true);
	// Run test fy from group sanity.
	RUN_TEST(sanity, fy);

	TEST_DONE();
})
