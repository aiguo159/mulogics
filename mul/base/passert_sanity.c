/*
@file mul_assert_sanity.c
*/

#include <stdio.h>

#include "mul/base/passert.h"

int main(int argc, const char *argv[])
{
	int test = 0;
	MUL_RASSERT(test == 0);
	MUL_DASSERT(test == 0);
	if (argc > 1) {
		sscanf(argv[1], "%d", &test);

		switch (test) {
		case 0:
			MUL_DASSERT(1);
			break;
		case 1:
			MUL_DASSERT(0);
			break;
		case 2:
			MUL_RASSERT(1);
			break;
		case 3:
			MUL_RASSERT(0);
			break;
		case 4:
			MUL_DASSERT_MSG(1, "will never see me");
			break;
		case 5:
			MUL_DASSERT_MSG(0, "0 & abort in debug mode\n");
			break;
		case 6:
			MUL_RASSERT_MSG(1, "will never see me");
			break;
		case 7:
			MUL_RASSERT_MSG(test != 7, "test case IS %d, abort\n", test);
			break;
		case 12:
			MUL_PROG_ERR("programming error, case=%d", 12);

#define MUL_CLIB_ASSERT_ONLY
#include "mul/base/passert.h"
		case 8:
			MUL_DASSERT(0);
			break;
		case 9:
			MUL_RASSERT(0);
			break;
		case 10:
			MUL_DASSERT_MSG(0, "additional message won't be printed");
			break;
		case 11:
			MUL_RASSERT_MSG(0, "additional message won't be printed");
			break;
		default:
			printf("usage: %s [0..11]\n    invalid test#: %s\n",
					argv[0], argv[1]);
		}
	} else {
		printf("usage: %s n\n    n: which test to run, a number in [0,11]\n",
				argv[0]);
	}
	return 0;
}
