/*
@file hash_djb2_unit.c

*/


#include "mul/base/ku_main.h"
#include "mul/base/simp_unit.h"

#include "mul/base/hash/djb2.h"

TEST_PREPARE(eMulUtContinueOnFail);

TEST_FN(hash_djb2,
{
	const char *sTest_0 = "ok ok";
	const char *sTest_1 = "ok ok test";
	uint32_t h0 = hash_djb2_str_m(sTest_0);
	uint32_t h1 = hash_djb2_str_sd(h0, &sTest_1[strlen(sTest_0)]);
	uint32_t h2 = hash_djb2_str_m(sTest_1);
	TEST_EQ(h2, h1);

	uint32_t h3 = hash_djb2_ns_m(sTest_1, 5);
	TEST_EQ(h3, h0);
	uint32_t h4 = hash_djb2_ns_sd(h3, &sTest_1[5], strlen(sTest_1) - 5);
	TEST_EQ(h4, h2);
});


KU_MAIN({
	RUN_TEST(hash_djb2, eMulUtContinueOnFail);

	TEST_DONE();
})
