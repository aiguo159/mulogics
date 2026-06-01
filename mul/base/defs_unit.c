/*

@file defs_unit.c

*/

#include <stddef.h>

#include "mul/base/defs.h"
#include "mul/base/ku_main.h"
#include "mul/base/simp_unit.h"

struct TestSt {
	int a;
	int ALIGNED(8) b;
	void ALIGNED(16) *p;
};

PACKED(
	struct PkXyz {
		char x;
		char y;
		int z;
	}
);

int foo(int x, int DBG_ARG(y))
{
	++x;

	DBG_ONLY(printf("%s: 2nd argument is %d\n", __func__, y));

	return x;
}

// Test FORMAT_PRINTF
FORMAT_PRINTF(1, 2)
static void test_printf_fn(const char *fmt, ...)
{
	(void)fmt;
}

// Test UNUSED_ARG
static int test_unused_arg(int UNUSED_ARG(unused_param))
{
	return 42;
}

TEST_PREPARE(eMulUtContinueOnFail);

TEST_FN(defs_unit,
{
	// Test LIKELY / UNLIKELY
	int a = 101;
	if (LIKELY(a == 101)) {
		TEST_EQ(101, a);
	}
	if (UNLIKELY(a == 32)) {
		TEST_EQ(101, a);
	}

	// Test TYPE_OF and PREFETCH
	TYPE_OF(a) b = 280;
	PREFETCH(&b);
	TEST_EQ(280, b);

	// Test ALIGNED
	struct TestSt v;
	unsigned long long nx = (unsigned long long)&v.b;
	// 8-byte aligned.
	TEST_EQ(nx, (nx >> 3) << 3);
	nx = (unsigned long long)&v.p;
	// 16-byte aligned.
	TEST_EQ(nx, (nx >> 4) << 4);
	v.p = NULL;

	// Test CONTAINER_OF and offsetof
	int *p = &v.b;
	TEST_EQ(&v, CONTAINER_OF(p, struct TestSt, b));
	TEST_EQ(offsetof(struct TestSt, a), 0);
	TEST_TRUE(offsetof(struct TestSt, b) >= sizeof(int));

	TYPE_OF(5) n = 10;

	GCC_ONLY(
		TYPE_OF(n) m = 10;
		TEST_EQ(m, n);
	)

	// Test PACKED
	struct PkXyz tx;
	TEST_EQ(2 + sizeof(int), sizeof(tx));

	// Test DBG_ARG / DBG_ONLY
	foo(5, 10);

	// Test MIN_OF2 / MAX_OF2
	TEST_EQ(5, MIN_OF2(5, 10));
	TEST_EQ(10, MAX_OF2(5, 10));
	TEST_EQ(-3, MIN_OF2(-3, 0));
	TEST_EQ(0, MAX_OF2(-3, 0));
	TEST_EQ(7, MIN_OF2(7, 7));
	TEST_EQ(7, MAX_OF2(7, 7));

	// Test MIN_OF2 / MAX_OF2 with side-effect safety (GCC only)
	GCC_ONLY(
		int side_a = 5;
		int side_b = 10;
		int min_result = MIN_OF2(side_a++, side_b++);
		TEST_EQ(5, min_result);
		TEST_EQ(6, side_a);  // Should only increment once
		TEST_EQ(11, side_b); // Should only increment once
	)

	// Test UNUSED_ARG
	TEST_EQ(42, test_unused_arg(999));

	// Test UNUSED_VAR
	int UNUSED_VAR(unused_local) = 123;

	// Test error codes enum
	TEST_EQ(0, eMulOK);
	TEST_EQ(0, eMulErrNone);
	TEST_EQ(-1, eMulErrGen);
	TEST_EQ(-2, eMulErrArg);
	TEST_EQ(-3, eMulErrMem);
	TEST_EQ(-4, eMulErrRange);
	TEST_EQ(-5, eMulErrNull);
	TEST_EQ(-6, eMulErrProg);
	TEST_TRUE(eMulOK == eMulErrNone);

	// Test MUL_USP_ONLY (user space only - should be active)
	MUL_USP_ONLY(
		int usp_val = 42;
		TEST_EQ(42, usp_val);
	)

	// Test LNX_KNL_ONLY (kernel only - should be inactive in user space)
	int knl_val = 0;
	LNX_KNL_ONLY(knl_val = 1;)
	TEST_EQ(0, knl_val);

	// Test MUL_MK_VAR_NAME
	int MUL_MK_VAR_NAME(test_var_, 123) = 456;
	TEST_EQ(456, test_var_123);

	// Test NDBG_ONLY (active when DEBUG is not defined)
#ifndef DEBUG
	int ndbg_val = 0;
	NDBG_ONLY(ndbg_val = 99;)
	TEST_EQ(99, ndbg_val);
#endif

	// Test IF_DBG_ELSE and IF_NDBG_ELSE
	int dbg_else_val = 0;
#ifdef DEBUG
	IF_DBG_ELSE(dbg_else_val = 1, dbg_else_val = 2);
	TEST_EQ(1, dbg_else_val);
#else
	IF_DBG_ELSE(dbg_else_val = 1, dbg_else_val = 2);
	TEST_EQ(2, dbg_else_val);
#endif

	int ndbg_else_val = 0;
#ifdef DEBUG
	IF_NDBG_ELSE(ndbg_else_val = 10, ndbg_else_val = 20);
	TEST_EQ(20, ndbg_else_val);
#else
	IF_NDBG_ELSE(ndbg_else_val = 10, ndbg_else_val = 20);
	TEST_EQ(10, ndbg_else_val);
#endif

	// Test FORMAT_PRINTF (compile-time check, just ensure it compiles)
	test_printf_fn("test %d", 42);
});


KU_MAIN({
	RUN_TEST(defs_unit, eMulUtContinueOnFail);
	TEST_DONE();
})
