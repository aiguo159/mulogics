/*
unit_core_pass.c

*/

#include "mul/base/unit_core.h"

#include "mul/base/ku_main.h"

// A "manual" test function.
int fx(void)
{
	// Do TEST_START() before any test expressions.
	TEST_START(eMulUtFollowGlobalOnFail);

	TEST_TRUE(true);
	TEST_TRUE(true);

	const char buf[] = "unit test is cool";
	TEST_STR_EQ("unit test is cool", buf);
	TEST_MEM_EQ("unit test is cool", buf, sizeof(buf));

	// Do TEST_END() after all test expressions.
	TEST_END();
}

// Create a test function.
TEST_FN(t_group, fy, eMulUtStopOn1stFail,
	int nx = 5;
	TEST_EQ(5, nx);
	TEST_EQ_M(5, nx, "of course");
	TEST_TRUE(nx > 3);
	TEST_PASS("unit test is cool");
	TEST_TRUE(nx < 6);
	TEST_EQ(NULL, MCU_TEST_DATA());
);

KU_MAIN({
	TEST_INIT();

	// Run "manual" test function by calling it directly.
	fx();

	// Or call it using RUN_TEST_FN() macro.
	RUN_TEST_FN(fx);

	TEST_SET_FLAGS(false, false, true);
	RUN_TEST(t_group, fy);

	// Invoke TEST_DONE() at the end.
	TEST_DONE();
})
