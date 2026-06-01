/*

*/

#include <linux/kernel.h>
#include <linux/module.h>

#include "mul/base/constructor.h"
#include "mul/linux/kernel/kpp_support.h"
#include "mul/linux/kernel/mod_utils.h"

MODULE_LICENSE("GPL");

MODULE_DESCRIPTION("cpp kernel test");

MODULE_VERSION("0.2");

extern const char *get_x(void);
extern int get_cnt(void);
extern void test_cpp_sx(void);

static __thread int _ny = 101;

static int __init mod_init(void)
{
	printk(KERN_INFO "test init %d\n", _ny);

	// Constructros of C++ global variables will be called here.
	kmod_run_init(0);

	//kmod_print_symbols_this();

	printk(KERN_INFO "got: %s: %d\n", get_x(), get_cnt());

	test_cpp_sx();

	return 0;
}

static void __exit mod_exit(void)
{
	printk(KERN_INFO "%s: %s, %d\n", __func__, get_x(), get_cnt());

	mul_destructors_run();
	__cxa_finalize(NULL);
	printk(KERN_INFO "test out.\n");
}

module_init(mod_init);
module_exit(mod_exit);

