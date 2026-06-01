/*
tiny_unit_sanity.c

*/

#include "mul/base/ku_main.h"
#include "mul/base/tiny_unit.h"

int t1(void)
{
	// Set to stop at the first failure.
	TEST_PREPARE(1);

	int nx = 1;
	TEST_EQ(1, nx);
	TEST_EQ_M(1, nx, "okok");

	TEST_END();
}

int t2(void)
{
	// Set to continue upon failure.
	TEST_PREPARE(0);

	int nx = 1;
	TEST_EQ(1, nx);
	TEST_EQ_M(1, nx, "okok");
	TEST_EQ(2, nx);
	TEST_EQ_M(2, nx, "not ==2");

	TEST_END();
}

KU_MAIN({
	t1();
	t2();
	return 0;
})
