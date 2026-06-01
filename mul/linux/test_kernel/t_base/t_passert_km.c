#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>

// for MUL_CASSERT
#include "mul/base/cpp_mix.h"
#include "mul/base/defs.h"

MODULE_LICENSE("Copyleft");

MODULE_DESCRIPTION("mul::base sanity test");

MODULE_VERSION("0.2");

// LOG only when ASSERT fails.
#define MUL_KNL_ASSERT_LOG_ONLY
#include "mul/base/passert.h"

// Default: log a message and do WARN() or WARN_ON().
static int test_assert_1(void)
{
	int nx = 0;

	MUL_CASSERT(sizeof(nx)==sizeof(int), VAR_nx_SZ_NOT_RIGHT);

	MUL_RASSERT(nx==0);
	MUL_RASSERT_MSG(nx==1, "nx (%d) not (%d) as expected", nx, 1);
	MUL_DASSERT_MSG(nx==1, "nx (%d) not (%d) as expected", nx, 1);

	return 0;
}

#undef MUL_KNL_ASSERT_LOG_ONLY

// Warn only when ASSERT fails.
#define MUL_KNL_ASSERT_WARN_ONLY
#include "mul/base/passert.h"

static int test_assert_2(void)
{
	int nx = 0;

	MUL_RASSERT(nx==0);
	MUL_RASSERT_MSG(nx==1, "nx (%d) not (%d) as expected", nx, 1);
	MUL_DASSERT_MSG(nx==1, "nx (%d) not (%d) as expected", nx, 1);

	return 0;
}

// MUL_RASSERT or MUL_DASSERT fails without MUL_KNL_ASSERT_LOG_ONLY or
// MUL_KNL_ASSERT_LOG_ONLY, it is going to be kernel "bug" and the module
// can't be removed.
static int test_assert_3(void)
{
	int nx = 0;

	MUL_RASSERT(nx==0);
	MUL_RASSERT_MSG(nx==1, "RA: nx (%d) not (%d) as expected", nx, 1);
	MUL_DASSERT_MSG(nx==1, "DA: nx (%d) not (%d) as expected", nx, 1);
	MUL_PROG_ERR("Something wrong, this shall never happen: %d\n", nx);

	return 0;
}

#undef MUL_KNL_ASSERT_WARN_ONLY

static int __init mul_base_test_start(void)
{
	int id = 0;

	printk(KERN_INFO "Testing mul::base %d\n", id++);
	test_assert_1();
	printk(KERN_INFO "Testing mul::base %d\n", id++);
	test_assert_2();
	printk(KERN_INFO "Testing mul::base %d\n", id++);
	test_assert_3();

	printk(KERN_INFO "Testing done\n");

	return 0;
}

static void __exit mul_base_test_out(void)
{
	printk(KERN_INFO "mul::base passert test out.\n");
}

module_init(mul_base_test_start);
module_exit(mul_base_test_out);
