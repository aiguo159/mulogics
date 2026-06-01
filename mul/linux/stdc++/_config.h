/**
@defgroup mulStd mul.std

@brief Standard Library Implementation
*/

/**
@file _config.h

@ingroup mulStd

*/

#ifndef MUL_STD_LINUX_KERNEL_CONFIG_H_
#define MUL_STD_LINUX_KERNEL_CONFIG_H_

// Size of Linux kernel struct mutex.
// Varies by kernel config (DEBUG_LOCK_ALLOC, MUTEX_SPIN_ON_OWNER, etc.).
// 128 bytes should be sufficient for most configurations.
// Verified at runtime in mutex.c with static_assert.
#define LNX_KNL_MTX_SZ 128

// Alignment for kernel structures (pointer alignment).
#define LNX_KNL_ALIGN alignof(void*)

#endif  // MUL_STD_LINUX_KERNEL_CONFIG_H_
