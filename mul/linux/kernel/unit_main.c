/**
@file unit_main.c

@brief Main function that runs all defined unit tests.

Add dependency "//mul/base:unit_main" in test target.
*/

#include "mul/base/ku_main.h"
#include "mul/base/unit.h"

KU_MAIN({
	LNX_KNL_ONLY(
		mul_constructors_run();
	)

	int nFailed = mcu_run_all_tests();
	LNX_KNL_ONLY(
		mul_destructors_run();
	)
	return (0 - nFailed);
})
