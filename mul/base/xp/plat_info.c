/*
@file plat_info.c

Platform information implementation.

*/

#include "mul/base/xp/plat_info.h"

// Helper macros for conditional values
#if MUL_PLTFM_ARCH_LITTLE_ENDIAN
#  define PLAT_INFO_LITTLE_ENDIAN true
#else
#  define PLAT_INFO_LITTLE_ENDIAN false
#endif

#if MUL_PLTFM_OS_UNIX
#  define PLAT_INFO_IS_UNIX true
#else
#  define PLAT_INFO_IS_UNIX false
#endif

#if MUL_PLTFM_OS_RTOS
#  define PLAT_INFO_IS_RTOS true
#else
#  define PLAT_INFO_IS_RTOS false
#endif

/// Global platform information instance.
const mulPlatInfo_t g_mul_plat_info = {
	.compilerName    = MUL_PLTFM_COMPILER_NAME,
	.compilerVersion = MUL_PLTFM_COMPILER_VERSION,
	.cStd            = MUL_PLTFM_C_STD,
	.cpuArch         = MUL_PLTFM_CPU_ARCH,
	.archBitLen      = MUL_PLTFM_ARCH_BIT_LEN,
	.isLittleEndian  = PLAT_INFO_LITTLE_ENDIAN,
	.osName          = MUL_PLTFM_OS_NAME,
	.isUnix          = PLAT_INFO_IS_UNIX,
	.isRtos          = PLAT_INFO_IS_RTOS,
};

void mul_print_platform_info(void* user_data, mulPrintFn_t* print_fn)
{
	const mulPlatInfo_t* pi = &g_mul_plat_info;

	print_fn(user_data, "Platform Info:\n");
	print_fn(user_data, "  OS:       %s%s%s\n",
	         pi->osName,
	         pi->isUnix ? " (Unix)" : "",
	         pi->isRtos ? " (RTOS)" : "");
	print_fn(user_data, "  CPU:      %s, %d-bit, %s-endian\n",
	         pi->cpuArch,
	         pi->archBitLen,
	         pi->isLittleEndian ? "little" : "big");
	print_fn(user_data, "  Compiler: %s (version %d)\n",
	         pi->compilerName,
	         pi->compilerVersion);
	print_fn(user_data, "  C Std:    C%d\n", pi->cStd);
}

#if !MUL_PLTFM_OS_LINUX_KERNEL

#include <stdio.h>
#include <stdarg.h>

// Wrapper for printf that matches mulPrintFn_t signature.
static int stdout_print_fn(void* user_data, const char* format, ...)
{
	(void)user_data;
	va_list args;
	va_start(args, format);
	int ret = vprintf(format, args);
	va_end(args);
	return ret;
}

void mul_print_platform_info_stdout(void)
{
	mul_print_platform_info(NULL, stdout_print_fn);
}
#endif  // !MUL_PLTFM_OS_LINUX_KERNEL
