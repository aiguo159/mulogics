/*
@file knl_int_sz.c

*/

#include <linux/init.h>  // Macros for __init __exit
#include <linux/module.h>
#include <linux/mutex.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Kernel struct sizes.");
MODULE_VERSION("1.0");

// initialization function.
// @return 0 if successful
static int __init hello_init(void)
{
	printk("#define LNX_KNL_MTX_SZ %d\n", (int)sizeof(struct mutex));
	return 0;
}

// Exit/cleanup function.
static void __exit hello_exit(void)
{
}

module_init(hello_init);
module_exit(hello_exit);
