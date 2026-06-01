/*
@file constructor_unit.c

*/

#include "mul/base/constructor.h"
#include "mul/base/ku_main.h"
#include "mul/base/printf_fn.h"
#include "mul/base/simp_unit.h"

static int nx = 10;
static int ny = 20;
static int nz = 30;

CONSTRUCTOR(fx)
{
	MUL_UT_PRINTF("constructor: %s\n", __func__);
	nx = 101;
}

CONSTRUCTOR(fy)
{
	MUL_UT_PRINTF("constructor: %s\n", __func__);
	ny = 92;
}

CONSTRUCTOR(fz)
{
	MUL_UT_PRINTF("constructor: %s\n", __func__);
	nz = 280;
}

DESTRUCTOR(fa)
{
	MUL_UT_PRINTF("destructor: %s\n", __func__);
	nx = 11;
}

DESTRUCTOR(fb)
{
	MUL_UT_PRINTF("destructor: %s\n", __func__);
	ny = 21;
}

DESTRUCTOR(fc)
{
	MUL_UT_PRINTF("destructor: %s\n", __func__);
	nz = 31;
}

TEST_PREPARE(eMulUtContinueOnFail);

TEST_FN(test_constructor,
{
	TEST_EQ(101, nx);
	TEST_EQ(92, ny);
	TEST_EQ(280, nz);
})

// kernel only
TEST_FN(test_destructor,
{
	TEST_EQ(11, nx);
	TEST_EQ(21, ny);
	TEST_EQ(31, nz);
})

KU_MAIN({
	LNX_KNL_ONLY(
		mul_constructors_run()
	);

	MUL_UT_PRINTF("nx=%d, ny=%d, nz=%d\n", nx, ny, nz);

	RUN_TEST(test_constructor, eMulUtContinueOnFail);

	LNX_KNL_ONLY(
		// We need to manually invoke destructors in kernel.
		mul_destructors_run();
		RUN_TEST(test_destructor, eMulUtContinueOnFail);
	)

	TEST_DONE();
})
