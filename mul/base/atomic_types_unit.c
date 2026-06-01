/*

@file atomic_types_unit.c

*/

#ifndef __cplusplus
#include <stdbool.h>
#endif

#include "mul/base/atomic_types.h"
#include "mul/base/defs.h"
#include "mul/base/simp_unit.h"

TEST_PREPARE(false);

#define TEST_TYPE(type) do {  \
	type nx = 0;  \
	++nx;  \
	TEST_EQ(1, nx);  \
	nx += 3;  \
	TEST_EQ(4, nx);  \
} while (0)

TEST_FN(test_atomic_int, {
	TEST_TYPE(atomic_int_t);
	TEST_TYPE(atomic_int32_t);
	TEST_TYPE(atomic_int64_t);
	TEST_TYPE(atomic_uint32_t);
	TEST_TYPE(atomic_uint64_t);

	// Make sure fixed-width atomics have enough bits.
	atomic_int32_t n1 = 0x7fffffff;
	TEST_EQ(0x7fffffff, n1);
	TEST_TRUE(n1 > 0x7ffffffe);

	atomic_int64_t n2 = 0x7fffffffffffffff;
	TEST_EQ(0x7fffffffffffffff, n2);
	TEST_TRUE(n2 > 0x7ffffffffffffffe);

	atomic_uint64_t n3 = 0xffffffffffffffff;
	TEST_EQ(0xffffffffffffffff, n3);
	TEST_TRUE(n3 > 0xfffffffffffffffe);

	atomic_uint32_t n4 = 0xffffffff;
	TEST_EQ(0xffffffff, n4);
	TEST_TRUE(n4 > 0xfffffffe);

	// Verify sizes
	TEST_EQ(4, sizeof(atomic_int32_t));
	TEST_EQ(4, sizeof(atomic_uint32_t));
	TEST_EQ(8, sizeof(atomic_int64_t));
	TEST_EQ(8, sizeof(atomic_uint64_t));

	// Verify sizes of fast types
	TEST_TRUE(sizeof(atomic_int_fast32_t) >= 4);
	TEST_TRUE(sizeof(atomic_uint_fast32_t) >= 4);
	TEST_TRUE(sizeof(atomic_int_fast64_t) >= 8);
	TEST_TRUE(sizeof(atomic_uint_fast64_t) >= 8);

	TEST_TYPE(atomic_int_fast32_t);
	TEST_TYPE(atomic_int_fast64_t);
	TEST_TYPE(atomic_uint_fast32_t);
	TEST_TYPE(atomic_uint_fast64_t);
});

TEST_FN(test_atomic_struct, {
	struct Base {
		int x;
		int y;
	};

	DEF_ATOMIC_TYPE(struct Base, atomicBase_t);
	atomicBase_t sx = (struct Base){.x = 101};
	struct Base sb = sx;
	TEST_EQ(101, sb.x);

	DEF_ATOMIC_VAR(struct Base, sy);
	sy = (struct Base){.x = 280};
	struct Base sd = sy;
	TEST_EQ(280, sd.x);

	// Test macro with primitive type
	DEF_ATOMIC_VAR(int, aprim);
	aprim = 42;
	int prim = aprim;
	TEST_EQ(42, prim);
});

TEST_FN(test_atomic_bool_n_flag, {
	atomic_bool_t bx = false;
	TEST_TRUE(!bx);
	bx = true;
	TEST_TRUE(bx);

	atomic_flag_t af = ATOMIC_FLAG_INIT;
	ATOMIC_FLAG_CLR(&af);
	TEST_TRUE(!ATOMIC_FLAG_TEST_N_SET(&af));
	TEST_TRUE(ATOMIC_FLAG_TEST_N_SET(&af));
});

int main(void)
{
	RUN_TEST(test_atomic_int, false);
	RUN_TEST(test_atomic_struct, false);
	RUN_TEST(test_atomic_bool_n_flag, false);
	TEST_DONE();
	return 0;
}
