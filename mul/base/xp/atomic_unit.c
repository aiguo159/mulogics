/*
@file atomic_unit.c

*/

#include "mul/base/xp/atomic.h"
#include "mul/base/ku_main.h"
#include "mul/base/simp_unit.h"

TEST_PREPARE(eMulUtContinueOnFail);

#define TEST_ATOMICS(__a_type, __v_type, __init) do {  \
	__a_type nx = __init(0);  \
	TEST_EQ(0, atomic_load(&nx));  \
	__a_type ny = __init(101);  \
	TEST_EQ(101, atomic_load(&ny));  \
	atomic_store(&nx, 101);  \
	TEST_EQ(101, atomic_load(&nx));  \
	\
	TEST_EQ(101, atomic_fetch_add_(&nx, 3));  \
	TEST_EQ(104, atomic_load(&nx));  \
	TEST_EQ(104, atomic_fetch_sub_(&nx, 10));  \
	TEST_EQ(94, atomic_load(&nx));  \
	\
	TEST_EQ(94, atomic_exchange(&nx, 237));  \
	TEST_EQ(237, atomic_load(&nx));  \
	\
	__v_type nz = 101;  \
	TEST_TRUE(!atomic_compare_exchange(&nx, &nz, 280));  \
	TEST_EQ(237, atomic_load(&nx));  \
	TEST_EQ(237, nz);  \
	TEST_TRUE(atomic_compare_exchange(&nx, &nz, 280));  \
	TEST_EQ(280, atomic_load(&nx));  \
	\
	TEST_EQ(280, atomic_fetch_and_(&nx, 379));  \
	nz = 280 & 379;  \
	TEST_EQ(nz, atomic_load(&nx));  \
	TEST_EQ(nz, atomic_fetch_or_(&nx, 651));  \
	nz = nz | 651;  \
	TEST_EQ(nz, atomic_load(&nx));  \
	TEST_EQ(nz, atomic_fetch_xor_(&nx, 747));  \
	nz = nz ^ 747;  \
	TEST_EQ(nz, atomic_load(&nx));  \
	\
	atomic_store(&nx, 101);  \
	atomic_add_(&nx, 37);  \
	TEST_EQ(101 + 37, atomic_load(&nx));  \
	atomic_add_(&nx, -29);  \
	TEST_EQ(101 + 37 - 29, atomic_load(&nx));  \
	atomic_add_(&nx, -183);  \
	TEST_EQ(101 + 37 - 29 - 183, atomic_load(&nx));  \
	\
	atomic_store(&nx, 101);  \
	atomic_sub_(&nx, 37);  \
	TEST_EQ(101 - 37, atomic_load(&nx));  \
	atomic_sub_(&nx, -29);  \
	TEST_EQ(101 - 37 + 29, atomic_load(&nx));  \
	atomic_sub_(&nx, -183);  \
	nz = 101 - 37 + 29 + 183;  \
	TEST_EQ(nz, atomic_load(&nx));  \
	TEST_TRUE(!atomic_sub_and_test_(&nx, 92));  \
	nz -= 92;  \
	TEST_EQ(nz, atomic_load(&nx));  \
	TEST_TRUE(atomic_sub_and_test_(&nx, nz));  \
	TEST_EQ(0, atomic_load(&nx));  \
	\
	atomic_inc_(&nx);  \
	TEST_EQ(1, atomic_load(&nx));  \
	atomic_store(&nx, 101);  \
	atomic_inc_(&nx);  \
	TEST_EQ(102, atomic_load(&nx));  \
	atomic_store(&nx, -92);  \
	atomic_inc_(&nx);  \
	TEST_EQ(-91, atomic_load(&nx));  \
	\
	atomic_dec_(&nx);  \
	TEST_EQ(-92, atomic_load(&nx));  \
	atomic_store(&nx, 101);  \
	atomic_dec_(&nx);  \
	TEST_EQ(100, atomic_load(&nx));  \
	atomic_store(&nx, 0);  \
	atomic_dec_(&nx);  \
	TEST_EQ(-1, atomic_load(&nx));  \
	\
	TEST_TRUE(atomic_inc_and_test_(&nx));  \
	TEST_TRUE(!atomic_inc_and_test_(&nx));  \
	TEST_TRUE(atomic_dec_and_test_(&nx));  \
	TEST_TRUE(!atomic_dec_and_test_(&nx));  \
	atomic_store(&nx, 77);  \
	TEST_TRUE(!atomic_dec_and_test_(&nx));  \
	\
	atomic_store(&nx, 101);  \
	TEST_EQ(128, atomic_add_return_(&nx, 27));  \
	nz = 128 - 131;  \
	TEST_EQ(nz, atomic_add_return_(&nx, -131));  \
	TEST_EQ(nz - 7, atomic_sub_return_(&nx, 7));  \
	TEST_EQ(nz - 7 + 31, atomic_sub_return_(&nx, -31));  \
	\
	atomic_flag_t fg = ATOMIC_FLAG_INIT;  \
	TEST_TRUE(!atomic_flag_test_and_set(&fg));  \
	TEST_TRUE(atomic_flag_test_and_set(&fg));  \
	atomic_flag_clear(&fg);  \
	TEST_TRUE(!atomic_flag_test_and_set(&fg));  \
} while (0)

TEST_FN(test_atomic_xp,
{
	TEST_ATOMICS(atomic_int_t, int, ATOMIC_INT_INIT);
	TEST_ATOMICS(atomic_int64_t, int64_t, ATOMIC_INT64_INIT);
});

KU_MAIN({
	RUN_TEST(test_atomic_xp, eMulUtContinueOnFail);

	TEST_DONE();
})
