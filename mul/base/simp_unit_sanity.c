#include "mul/base/ku_main.h"
#include "mul/base/simp_unit.h"

// Do this before any test function.
TEST_PREPARE(eMulUtContinueOnFail);

// Define a test function: test name followed by lines of code.
TEST_FN(t_y,
	int nx = 5;
	TEST_EQ(5, nx);
	TEST_EQ(6, nx);

	TEST_EQ_M(6, nx, "you shouldn't see me if eMulUtStopOn1stFail.");

	const char s0[] = "test";
	TEST_STR_EQ(s0, "test");
	TEST_STR_EQ_M(s0, "test", "impossible!");

	TEST_STR_EQ_M(s0, "tesg", "of course this fails");

	char s1[] = "test";
	TEST_MEM_EQ(s0, s1, 4);
	TEST_MEM_EQ_M(s0, s1, 4, "impossible");
	s1[2] = 'k';
	TEST_MEM_EQ(s0, s1, 4);
	TEST_MEM_EQ_M(s0, s1, 4, "as expected");
)

TEST_FN(t_0,
	int nx = 5;
	TEST_EQ(5, nx);
	TEST_EQ(5, nx);
)

// Instead of using TEST_FN() to declare a test function, you can also
// define your own test function.
int t_x(void)
{
	// Call this at the very beginning of a test function.
	TEST_START(eMulUtContinueOnFail);

	int nx = 5;
	TEST_EQ(5, nx);
	TEST_EQ(6, nx);
	TEST_EQ_M(5, nx, "you shouldn't see me since this test will not fail");
	TEST_EQ_M(6, nx, "you got me: nx (%d) is not 6!", nx);

	// Call this at the end of a test function.
	TEST_END();
}

// Test runner function that runs a series of tests.
static int run_tests_1(void)
{
	// Use RUN_TEST() to invoke a test function defined using TEST_FN().
	RUN_TEST(t_0, eMulUtStopOn1stFail); // 2 tests, 2 pass

	// Or, call your own defined test function directly.
	t_x();  // 4 tests, 2 fail

	// Can also invoke a test function directly with one parameter:
	// continuation policy on failure.
	t_y(eMulUtContinueOnFail);  // 10 tests, 5 fail

	RUN_TEST(t_y, eMulUtStopOn1stFail);  // 2 tests, 1 fail

	// 2 tests, 1 fail
	RUN_TEST(t_y, eMulUtStopOn1stFail);

	// Call this at the end of test.
	TEST_DONE();
}

// Most of the time, you will want to write a test runner like this.
static int run_tests_2(void)
{
	RUN_TEST(t_0, eMulUtStopOn1stFail); // 2 tests, 2 pass
	RUN_TEST(t_y, eMulUtStopOn1stFail);  // 2 tests, 1 fail

	// Shall not run with global eMulUtStopOn1stFail set.
	RUN_TEST(t_y, eMulUtStopOn1stFail);

	TEST_DONE();
}

int simp_unit_sanity(void)
{
	int errCnt = 0;

	run_tests_1();

	// White-box check
	if (_g_mulSimpUnitTestExpTotCnt != 20) {
		++errCnt;
		MUL_UT_PRINTF(
				"implementation error! the total # of tests not what expected: "
				"%d (expect %d)\n", _g_mulSimpUnitTestExpTotCnt, 9);
	}
	if (_g_mulSimpUnitTestExpFailCnt != 9) {
		++errCnt;
		MUL_UT_PRINTF(
				"implementation error! the total # of failures not what "
				"expected: %d (expect %d)\n", _g_mulSimpUnitTestExpFailCnt, 5);
	} else if (_g_mulSimpUnitTestExpTotCnt == 20) {
		MUL_UT_PRINTF("-> sanity check OK\n");
	}

	// Reset counters for another test run.
	MUL_UT_CLR_COUNTERS();
	MUL_UT_SET_STOP_ON_FAIL(eMulUtStopOn1stFail);

	MUL_UT_PRINTF("\n-> running tests with eMulUtStopOn1stFail ->\n");
	run_tests_2();

	// White-box check
	if (_g_mulSimpUnitTestExpTotCnt != 4) {
		++errCnt;
		MUL_UT_PRINTF(
				"implementation error! the total # of tests not what expected: "
				"%d (expect %d)\n", _g_mulSimpUnitTestExpTotCnt, 9);
	}
	if (_g_mulSimpUnitTestExpFailCnt != 1) {
		++errCnt;
		MUL_UT_PRINTF(
				"implementation error! the total # of failures not what "
				"expected: %d (expect %d)\n", _g_mulSimpUnitTestExpFailCnt, 5);
	} else if (_g_mulSimpUnitTestExpTotCnt == 4) {
		MUL_UT_PRINTF("-> sanity check OK\n");
	} else {
		++errCnt;
		MUL_UT_PRINTF("-> failed sanity check\n");
	}

	return errCnt;
}

// You can run unit test in a user space program or a kernel module.

KU_MAIN(
	return simp_unit_sanity();
)
