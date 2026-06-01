/*
@file cpp_mix_unit.c

Unit tests for cpp_mix.h macros.
Can be compiled as both C and C++ code.
*/

#include "mul/base/cpp_mix.h"
#include "mul/base/ku_main.h"
#include "mul/base/simp_unit.h"

// Test MUL_CASSERT_G at global scope
MUL_CASSERT_G(sizeof(int) >= 4, INT_MUST_BE_AT_LEAST_4_BYTES);
MUL_CASSERT_G(1 + 1 == 2, BASIC_MATH_WORKS);

TEST_PREPARE(eMulUtContinueOnFail);

TEST_FN(cpp_mix_unit,
{
	// Test MUL_CASSERT (local scope)
	MUL_CASSERT(sizeof(char) == 1, CHAR_IS_1_BYTE);
	MUL_CASSERT(100 > 50, HUNDRED_GT_FIFTY);

	// Test ST_CAST
	long lval = 12345;
	int ival = ST_CAST(int, lval);
	TEST_EQ(12345, ival);

	// Test RE_CAST
	int arr[4] = {1, 2, 3, 4};
	char *pchar = RE_CAST(char*, arr);
	TEST_PTR_EQ(arr, pchar);

	// Test CONST_CAST
	const int cval = 42;
	const int *pcval = &cval;
	int *pval = CONST_CAST(int*, pcval);
	TEST_EQ(42, *pval);

	// Test CPP_ONLY / C_ONLY
	int cpp_val = 0;
	int c_val = 0;
	CPP_ONLY(cpp_val = 100;)
	C_ONLY(c_val = 200;)

#ifdef __cplusplus
	TEST_EQ(100, cpp_val);
	TEST_EQ(0, c_val);
#else
	TEST_EQ(0, cpp_val);
	TEST_EQ(200, c_val);
#endif
});

KU_MAIN({
	RUN_TEST(cpp_mix_unit, eMulUtContinueOnFail);
	TEST_DONE();
})
