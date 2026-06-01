/**
@file unit_main.c

@brief Main function that runs all defined unit tests.

Add dependency "//mul/base:unit_main" in test target.
*/

#include "mul/base/unit.h"

int main()
{
	return (0 - mcu_run_all_tests());
}
