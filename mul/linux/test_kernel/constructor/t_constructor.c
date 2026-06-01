#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>

#include "mul/base/constructor.h"
#include "mul/base/constructor_pri.h"
#include "mul/base/passert.h"
#include "mul/linux/kernel/mod_utils.h"

MODULE_LICENSE("GPL");

MODULE_AUTHOR("Aiguo Fei");

MODULE_DESCRIPTION("mul::base constructor test");

MODULE_VERSION("0.2");

int _g_acc = 0;

CONSTRUCTOR(init_f0)
{
	printk(KERN_INFO "init-0: %d\n", _g_acc);
	++_g_acc;
	printk(KERN_INFO "init-0-again: %d\n", _g_acc);
}

CONSTRUCTOR(ctrfa)
{
	printk(KERN_INFO "herety: %d\n", _g_acc);
	++_g_acc;
	printk(KERN_INFO "herety-again: %d\n", _g_acc);
}

DESTRUCTOR(dstry)
{
	printk(KERN_INFO "eyrksers\n");
}

static int __init mul_base_test_start(void)
{
	printk(KERN_INFO "Running mul::base constructor tests ...\n");

	// Call this or mul_constructors_run() at the beigining of __init.
	kmod_run_init(0);

	//kmod_print_symbols_this();

	printk(KERN_INFO "Testing done\n");

	return 0;
}

static void __exit mul_base_test_out(void)
{
	// Call this or kmod_run_fini(0) at the end of __exit.
	mul_destructors_run();
	mul_destructor_pri_run();
	printk(KERN_INFO "mul::base test out.\n");
}

module_init(mul_base_test_start);
module_exit(mul_base_test_out);

