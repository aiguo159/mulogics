/*
*/

#include <inttypes.h>
#include <stddef.h>

#include "mul/base/base.h"

// Need update to make xp/atomic.h work for newer kernel
#include "mul/base/xp/atomic.h"

extern "C" {

static int nx = 77;
DESTRUCTOR(fa)
{
	MUL_PRINTF("destructor: %s\n", __func__);
	nx = 11;
	MUL_RASSERT(nx == 11);
}

static void all_base_tests(void)
{
	// Atomic.
	atomic_int_t ai1 = ATOMIC_INT_INIT(92);
	atomic_int64_t ai2 = ATOMIC_INT64_INIT(101);
	atomic_add_(&ai1, 11);
	atomic_sub_(&ai2, 77);
	MUL_PRINTF("atomic: %d, %" PRId64 "\n",
			atomic_load(&ai1), atomic_load(&ai2));

	// buf print
	const char buf[] = "test buf_printf";
	mul_buf_printf_fx_offset(0, mul_ext_printf, buf, 37);
	mul_buf_printf_fx_addr(  0, mul_ext_printf, buf, 37);
	mul_buf_printf(0, mul_ext_printf, mul_printf_fx_empty, buf, 37);
}

CONSTRUCTOR(run_test)
{
	all_base_tests();
}

}
