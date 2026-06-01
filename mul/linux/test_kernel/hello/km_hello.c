/*
@file km_hello.c

*/

#include <linux/module.h>
#include <linux/printk.h>

int init_module(void)
{
	printk(KERN_INFO "Hello!\n");
	return 0;
}

void cleanup_module(void)
{
	printk(KERN_INFO "Goodbye!\n");
}

MODULE_LICENSE("GPL");
