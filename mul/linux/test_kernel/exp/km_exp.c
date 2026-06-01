/*

@file km_exp.c

Tested here:

- kernel atomics.
- C11 generic functions.

*/

#include <asm/atomic.h>
//#include <asm/linkage.h>
//#include <linux/linkage.h>
#include <linux/kernel.h>
#include <linux/module.h>

inline uint64_t atomic_cntr64_inc(volatile uint64_t *uc) {
  return ++(*uc);
}

inline uint32_t atomic_cntr32_inc(volatile uint32_t *uc) {
  return ++(*uc);
}

#define atomic_cntr_inc(X) _Generic((X), \
uint64_t * : atomic_cntr64_inc, \
uint32_t * : atomic_cntr32_inc \
)(X)

static __thread int _na = 0;

int init_module(void)
{
	printk(KERN_INFO "km-exp start\n");

	atomic_t ax = ATOMIC_INIT(3);
	printk(KERN_INFO "cmp-x-1: %d\n", atomic_cmpxchg(&ax, 5, 7));
	printk(KERN_INFO "cmp-x-2: %d\n", atomic_cmpxchg(&ax, 3, 9));

	int nx = 33;
	printk(KERN_INFO "try-1: %d; %d\n", atomic_try_cmpxchg(&ax, &nx, 67), nx);
	nx = 9;
	printk(KERN_INFO "try-2: %d; %d\n", atomic_try_cmpxchg(&ax, &nx, 67), nx);
	printk(KERN_INFO "cx: %d\n", atomic_xchg(&ax, 5));

	uint32_t ux = 101;
	printk(KERN_INFO "ux: %u; na: %d\n", atomic_cntr_inc(&ux), _na);

	return 0;
}

void cleanup_module(void)
{
	printk(KERN_INFO "km-exp done\n");
}

MODULE_LICENSE("GPL");
