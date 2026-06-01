/**
@file plat_info.h

Platform information structure and utilities.

@ingroup mulBase
*/

#ifndef MUL_BASE_XP_PLAT_INFO_H_
#define MUL_BASE_XP_PLAT_INFO_H_

#include "mul/base/xp/platform.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Platform information structure.
/// Contains compile-time platform detection results.
typedef struct mulPlatInfo {
	// Compiler
	const char* compilerName;
	int         compilerVersion;

	// C standard (when compiled as C)
	int         cStd;

	// CPU architecture
	const char* cpuArch;
	int         archBitLen;
	bool        isLittleEndian;

	// Operating system
	const char* osName;
	bool        isUnix;
	bool        isRtos;
} mulPlatInfo_t;

/// Global platform information (defined in plat_info.c).
extern const mulPlatInfo_t g_mul_plat_info;

/// Print function signature for mul_print_platform_info().
typedef int (mulPrintFn_t)(void* user_data, const char* format, ...);

/// Print platform information using a custom print function.
/// @param user_data  User data passed to print_fn.
/// @param print_fn   Printf-like function to use for output.
void mul_print_platform_info(void* user_data, mulPrintFn_t* print_fn);

#if !MUL_PLTFM_OS_LINUX_KERNEL
/// Print platform information to stdout.
void mul_print_platform_info_stdout(void);
#endif

#ifdef __cplusplus
}
#endif

#endif // MUL_BASE_XP_PLAT_INFO_H_
