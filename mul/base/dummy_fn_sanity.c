/*
@file dummy_fn_sanity.c

*/

#include "mul/base/dummy_fn.h"
#include "mul/base/ku_main.h"

KU_MAIN({
	mul_dummy_void();
	mul_dummy_1pvoid(0);
	mul_dummy_void0();

	return 0;
})
