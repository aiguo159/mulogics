/*

@file unit_sanity_main.c

*/

#include "mul/base/ku_main.h"
#include "mul/base/printf_fn.h"
#include "mul/base/unit.h"

KU_MAIN({
	LNX_KNL_ONLY(
		mul_constructors_run();
	);

	mcu_print_test_info(NULL, mul_ext_printf);
	int nx = mcu_run_all_tests();  //mcu_run_test_group("another");

	LNX_KNL_ONLY(
		mul_destructors_run();
	)
	return (0 - nx);
})
