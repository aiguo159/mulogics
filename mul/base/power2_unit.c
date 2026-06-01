/*
@file power2_unit.c

*/

#include "mul/base/power2.h"

#include "mul/base/unit.h"

TEST_FN(power2, is, eMulUtContinueOnFail, {
	int n0 = 12345;
	int n1 = (2<<13);

	TEST_TRUE(!MUL_IS_POWER2(n0));
	TEST_TRUE(MUL_IS_POWER2(n1));
	TEST_TRUE(!MUL_IS_POWER2(345));
	TEST_TRUE(MUL_IS_POWER2(32));
	TEST_TRUE(MUL_IS_POWER2(1024));
})

TEST_FN(power2, round_up, eMulUtContinueOnFail, {
	int n0 = 7;
	TEST_EQ(8, pwr2_rndup_int(n0));
	TEST_EQ(8, pwr2_rndup_int(6));

	uint16_t n1 = 579;
	TEST_EQ(1024, pwr2_rndup_u16(n1));
	TEST_EQ(1024, pwr2_rndup_u16(937));

	uint32_t n2 = 1713;
	TEST_EQ(2048, pwr2_rndup_u32(n2));
	TEST_EQ(2048, pwr2_rndup_u32(1962));

	unsigned int n3 = 3769;
	TEST_EQ(4096, pwr2_rndup_uint(n3));
	TEST_EQ(4096, pwr2_rndup_uint(4000));

#ifndef __cplusplus
	TEST_EQ(8, pwr2_rndup_(n0));
	TEST_EQ(8, pwr2_rndup_(6));
	TEST_EQ(1024, pwr2_rndup_u16(n1));
	TEST_EQ(1024, pwr2_rndup_u16(937));
	TEST_EQ(2048, pwr2_rndup_(n2));
	TEST_EQ(2048, pwr2_rndup_(1962));

#endif
})
