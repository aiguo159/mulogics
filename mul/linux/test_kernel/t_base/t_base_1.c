/*

@file: t_base_1.c

Tested here:

- constructor & destructor functions.
- KU_CF_MAIN() from "mul/linux/ku_cf_main.h" that simplifies the creation of
  kernel module functions.

*/

//#include <stdint.h>

#include "mul/base/xp/atomic.h"
#include "mul/base/buf_printf.h"
#include "mul/base/constructor.h"
#include "mul/base/defs.h"
/*#include "mul/base/dummy_fn.h"
#include "mul/base/fn_types.h"
#include "mul/base/malloc_fn.h"
#include "mul/base/malloc_types.h"
#include "mul/base/occasional.h"
*/
#include "mul/base/passert.h"
#include "mul/base/printf_fn.h"
/*#include "mul/base/printf_types.h"
#include "mul/base/shorty.h"
*/

#include "mul/linux/kernel/ku_cf_main.h"
#include "mul/linux/kernel/mod_utils.h"

#include "mul/base/xio.h"

int nx = 77;
CONSTRUCTOR(yetan)
{
	MUL_PRINTF("constructor: %s\n", __func__);
	nx = 11;
	MUL_RASSERT(nx == 11);
}

DESTRUCTOR(fa)
{
	MUL_PRINTF("destructor: %s\n", __func__);
	nx = 11;
}

DESTRUCTOR(fb)
{
	MUL_PRINTF("destructor: %s\n", __func__);
	nx = 11;
}

DESTRUCTOR(fc)
{
	MUL_PRINTF("destructor: %s\n", __func__);
	nx = 11;
	//MUL_RASSERT(nx == 11);
}

static int t_dbg_var(int UNUSED_ARG(n0), int DBG_ARG(n1))
{
	DBG_VAR(int, nx);
	DBG_VARX(int, ny, 3);
	DBG_SET(n1, n1 + 1);
	DBG_ONLY(nx = 2);
	DBG_ONLY(printk("dbg vars: n1=%d, nx=%d, ny=%d\n", n1, nx, ny));

	return 0;
}

static void test_base_1(void)
{
	t_dbg_var(101, 92);

	// Atomic.
	atomic_int_t ai1 = ATOMIC_INT_INIT(92);
	atomic_int64_t ai2 = ATOMIC_INT64_INIT(101);
	atomic_add_(&ai1, 11);
	atomic_sub_(&ai2, 77);
	MUL_PRINTF("atomic: %d, %lld\n", atomic_load(&ai1), atomic_load(&ai2));

	// buf print
	const char buf[] = "test buf_printf";
	mul_buf_printf_fx_offset(0, mul_ext_printf, buf, 37);
	mul_buf_printf_fx_addr(  0, mul_ext_printf, buf, 37);
	mul_buf_printf(0, mul_ext_printf, mul_printf_fx_empty,
			buf, 37);
}

// @todo: more test functions.

KU_CF_MAIN({
	int id = 0;

	printk(KERN_INFO "Testing mul::base %d\n", id++);
	test_base_1();

	printk(KERN_INFO "Testing done\n");

	return 0;
})

