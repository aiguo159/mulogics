/**
@file ku_main.h

@brief Helper macro to declare a "main" function for both kernel (module) and
user space, mostly for sanity tests & unit tests.

@ingroup mulBase
*/

#ifndef MUL_BASE_KU_MAIN_H_
#define MUL_BASE_KU_MAIN_H_

#ifdef __KERNEL__
#include <linux/kernel.h>
#include <linux/module.h>

#define KU_MAIN(...)  \
static int  __init mul_ku_init(void)  {  \
	printk(KERN_DEBUG "mul test init: %s.\n", __FILE__);  \
	__VA_ARGS__; }  \
static void __exit mul_ku_exit(void) {  \
	printk(KERN_DEBUG "mul test out: %s.\n", __FILE__);  \
}  \
MODULE_LICENSE("GPL");  \
module_init(mul_ku_init);  \
module_exit(mul_ku_exit);

#else

#define KU_MAIN(...)  \
int main(void) { __VA_ARGS__; }

#endif


#endif  // MUL_BASE_KU_MAIN_H_
