/**
@file kpp_main.h

@brief Helper macro to declare a "main" function for both kernel (module) and
user space, mostly for sanity tests & unit tests;
with support for C++ in kernel.

@ingroup mulBase

*/

#ifndef MUL_BASE_KPP_MAIN_HPP_
#define MUL_BASE_KPP_MAIN_HPP_

#ifdef __KERNEL__
#include <linux/kernel.h>
#include <linux/module.h>

#include "mul/base/constructor_pri.h"
#include "mul/linux/kernel/kpp_support.h"
#include "mul/linux/kernel/mod_utils.h"

#define KPP_MAIN(...)  \
static int  __init mul_kpp_init(void)  {  \
	printk(KERN_DEBUG "mul-kpp init: %s.\n", __FILE__);  \
	kmod_run_init(0);  \
	__VA_ARGS__; }  \
static void __exit mul_kpp_exit(void) {  \
	mul_destructors_run();  \
	mul_destructor_pri_run();  \
	__cxa_finalize(NULL);  \
	printk(KERN_DEBUG "mul-kpp exit: %s.\n", __FILE__);  \
}  \
MODULE_LICENSE("GPL");  \
module_init(mul_kpp_init);  \
module_exit(mul_kpp_exit);

#else

#define KPP_MAIN(...)  \
int main(void) { __VA_ARGS__; }

#endif

#endif  // MUL_BASE_KPP_MAIN_HPP_
