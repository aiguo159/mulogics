/*
@file power2_unit.cpp

*/

#include "mul/base/power2_unit.c"

TEST_FN(power2, t_cpp, eMulUtContinueOnFail, {
	int n0 = 7;
	TEST_EQ(8, mul::pwr2_rndup(n0));
	TEST_EQ(8, mul::pwr2_rndup(6));

	uint16_t n1 = 579;
	TEST_EQ(1024, mul::pwr2_rndup(n1));
	TEST_EQ(1024, mul::pwr2_rndup(937));
})
