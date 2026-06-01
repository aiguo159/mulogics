/**
@file platform_c.c

Test program to print platform info using the C API.
*/

#include "mul/base/xp/plat_info.h"

#include <stdio.h>

int main(void) {
	printf("Platform Info (C API):\n");
	printf("======================\n");
	mul_print_platform_info_stdout();
	return 0;
}
