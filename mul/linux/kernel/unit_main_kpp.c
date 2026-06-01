/**
@file unit_main_kpp.c

@brief Main function that runs all defined unit tests, with support for C++
in Linux kernel.
*/

#include "mul/base/kpp_main.h"
#include "mul/base/unit.h"

KPP_MAIN({
	int nFailed = mcu_run_all_tests();
	return (0 - nFailed);
})
