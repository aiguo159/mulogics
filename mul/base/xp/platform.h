/**
@file platform.h

Platform definitions.

Detect platform by checking compiler's pre-defined preprocessor macros.

@ingroup mulBase
*/

#ifndef MUL_BASE_XP_PLATFORM_H_
#define MUL_BASE_XP_PLATFORM_H_

#ifdef MUL_PLTFM_EXPLICIT_CFG

/* Use explicit platform config file:
gcc -DMUL_PLTFM_EXPLICIT_CFG="<path/xx_platform.h>" ...
or,
gcc -DMUL_PLTFM_EXPLICIT_CFG=\"path/xx_platform.h\" ...
*/
#include MUL_PLTFM_EXPLICIT_CFG

#else

// ============================================================================
// Compiler Detection
// ============================================================================

#if defined(__clang__)
	#define MUL_PLTFM_COMPILER_CLANG 1
	#define MUL_PLTFM_COMPILER_NAME "clang"
	#define MUL_PLTFM_COMPILER_VERSION \
		(__clang_major__ * 10000 + __clang_minor__ * 100 + __clang_patchlevel__)
	// Clang variants
	#if defined(__apple_build_version__)
		#define MUL_PLTFM_CLANG_VARIANT_APPLE 1
		#define MUL_PLTFM_CLANG_VARIANT "apple"
	#elif defined(__ANDROID__)
		#define MUL_PLTFM_CLANG_VARIANT_ANDROID 1
		#define MUL_PLTFM_CLANG_VARIANT "android"
	#elif defined(__EMSCRIPTEN__)
		#define MUL_PLTFM_CLANG_VARIANT_EMSCRIPTEN 1
		#define MUL_PLTFM_CLANG_VARIANT "emscripten"
	#else
		#define MUL_PLTFM_CLANG_VARIANT_UPSTREAM 1
		#define MUL_PLTFM_CLANG_VARIANT "upstream"
	#endif
#elif defined(__GNUC__)
	#define MUL_PLTFM_COMPILER_GCC 1
	#define MUL_PLTFM_COMPILER_NAME "gcc"
	#define MUL_PLTFM_COMPILER_VERSION \
		(__GNUC__ * 10000 + __GNUC_MINOR__ * 100 + __GNUC_PATCHLEVEL__)
#elif defined(_MSC_VER)
	#define MUL_PLTFM_COMPILER_MSVC 1
	#define MUL_PLTFM_COMPILER_NAME "msvc"
	#define MUL_PLTFM_COMPILER_VERSION _MSC_VER
#else
	#define MUL_PLTFM_COMPILER_UNKNOWN 1
	#define MUL_PLTFM_COMPILER_NAME "unknown"
	#define MUL_PLTFM_COMPILER_VERSION 0
#endif

// ============================================================================
// C Standard Detection
// ============================================================================

// C standard detection via __STDC_VERSION__
#if defined(__STDC_VERSION__)
	#if __STDC_VERSION__ >= 202311L
		#define MUL_PLTFM_C_STD 23
	#elif __STDC_VERSION__ >= 201710L
		#define MUL_PLTFM_C_STD 17
	#elif __STDC_VERSION__ >= 201112L
		#define MUL_PLTFM_C_STD 11
	#elif __STDC_VERSION__ >= 199901L
		#define MUL_PLTFM_C_STD 99
	#elif __STDC_VERSION__ >= 199409L
		#define MUL_PLTFM_C_STD 94
	#else
		#define MUL_PLTFM_C_STD 89
	#endif
#elif defined(__STDC__)
	#define MUL_PLTFM_C_STD 89
#else
	#define MUL_PLTFM_C_STD 0
#endif

// ============================================================================
// Endianness Detection
// ============================================================================

#if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && \
    defined(__ORDER_BIG_ENDIAN__)
	// GCC/Clang style
	#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
		#define MUL_PLTFM_ARCH_LITTLE_ENDIAN 1
	#elif __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
		#define MUL_PLTFM_ARCH_BIG_ENDIAN 1
	#else
		#error "MUL: Unsupported endianness (not little, nor big)."
	#endif
#elif defined(_MSC_VER)
	// MSVC: x86/x64/ARM are little-endian
	#define MUL_PLTFM_ARCH_LITTLE_ENDIAN 1
#elif defined(__LITTLE_ENDIAN__) || defined(__ARMEL__) || \
      defined(__THUMBEL__) || defined(__AARCH64EL__) || \
      defined(_MIPSEL) || defined(__MIPSEL) || defined(__MIPSEL__)
	#define MUL_PLTFM_ARCH_LITTLE_ENDIAN 1
#elif defined(__BIG_ENDIAN__) || defined(__ARMEB__) || \
      defined(__THUMBEB__) || defined(__AARCH64EB__) || \
      defined(_MIPSEB) || defined(__MIPSEB) || defined(__MIPSEB__)
	#define MUL_PLTFM_ARCH_BIG_ENDIAN 1
#else
	#error "MUL: Cannot determine endianness."
#endif

// ============================================================================
// CPU Architecture Detection
// ============================================================================

#if defined(__x86_64__) || defined(_M_X64) || defined(__amd64__)
	#define MUL_PLTFM_ARCH_BIT_64 1
	#define MUL_PLTFM_ARCH_BIT_LEN 64
	#define MUL_PLTFM_CPU_X86_64 1
	#define MUL_PLTFM_CPU_ARCH "x86_64"

#elif defined(__i386__) || defined(_M_IX86) || defined(__i386)
	#define MUL_PLTFM_ARCH_BIT_32 1
	#define MUL_PLTFM_ARCH_BIT_LEN 32
	#define MUL_PLTFM_CPU_X86 1
	#define MUL_PLTFM_CPU_ARCH "x86"

#elif defined(__aarch64__) || defined(_M_ARM64)
	#define MUL_PLTFM_ARCH_BIT_64 1
	#define MUL_PLTFM_ARCH_BIT_LEN 64
	#define MUL_PLTFM_CPU_ARM64 1
	#define MUL_PLTFM_CPU_ARCH "arm64"

#elif defined(__arm__) || defined(_M_ARM)
	#define MUL_PLTFM_ARCH_BIT_32 1
	#define MUL_PLTFM_ARCH_BIT_LEN 32
	#define MUL_PLTFM_CPU_ARM 1
	#define MUL_PLTFM_CPU_ARCH "arm"

#elif defined(__riscv)
	#if __riscv_xlen == 64
		#define MUL_PLTFM_ARCH_BIT_64 1
		#define MUL_PLTFM_ARCH_BIT_LEN 64
		#define MUL_PLTFM_CPU_RISCV64 1
		#define MUL_PLTFM_CPU_ARCH "riscv64"
	#elif __riscv_xlen == 32
		#define MUL_PLTFM_ARCH_BIT_32 1
		#define MUL_PLTFM_ARCH_BIT_LEN 32
		#define MUL_PLTFM_CPU_RISCV32 1
		#define MUL_PLTFM_CPU_ARCH "riscv32"
	#else
		#error "MUL: Unsupported RISC-V word size."
	#endif

#elif defined(__mips64) || defined(__mips64__)
	#define MUL_PLTFM_ARCH_BIT_64 1
	#define MUL_PLTFM_ARCH_BIT_LEN 64
	#define MUL_PLTFM_CPU_MIPS64 1
	#define MUL_PLTFM_CPU_ARCH "mips64"

#elif defined(__mips__) || defined(__mips)
	#define MUL_PLTFM_ARCH_BIT_32 1
	#define MUL_PLTFM_ARCH_BIT_LEN 32
	#define MUL_PLTFM_CPU_MIPS 1
	#define MUL_PLTFM_CPU_ARCH "mips"

#elif defined(__wasm64__)
	#define MUL_PLTFM_ARCH_BIT_64 1
	#define MUL_PLTFM_ARCH_BIT_LEN 64
	#define MUL_PLTFM_CPU_WASM64 1
	#define MUL_PLTFM_CPU_ARCH "wasm64"

#elif defined(__wasm32__) || defined(__wasm__) || defined(__EMSCRIPTEN__)
	#define MUL_PLTFM_ARCH_BIT_32 1
	#define MUL_PLTFM_ARCH_BIT_LEN 32
	#define MUL_PLTFM_CPU_WASM32 1
	#define MUL_PLTFM_CPU_ARCH "wasm32"

#else
	#define MUL_PLTFM_CPU_UNKNOWN 1
	#define MUL_PLTFM_CPU_ARCH "unknown"
	// Try to detect bit width from pointer size
	#if defined(__SIZEOF_POINTER__)
		#if __SIZEOF_POINTER__ == 8
			#define MUL_PLTFM_ARCH_BIT_64 1
			#define MUL_PLTFM_ARCH_BIT_LEN 64
		#elif __SIZEOF_POINTER__ == 4
			#define MUL_PLTFM_ARCH_BIT_32 1
			#define MUL_PLTFM_ARCH_BIT_LEN 32
		#endif
	#endif
#endif

// ============================================================================
// Operating System Detection
// ============================================================================

// Linux kernel module detection (must be checked first)
#if defined(__KERNEL__) || defined(MODULE)
	#define MUL_PLTFM_OS_LINUX_KERNEL 1
	#define MUL_PLTFM_OS_NAME "linux_kernel"
	// No MUL_PLTFM_OS_UNIX - kernel modules don't have userspace APIs

#elif defined(__linux__) || defined(__linux) || defined(linux)
	#define MUL_PLTFM_OS_UNIX 1
	#define MUL_PLTFM_OS_LINUX 1

	#if defined(__ANDROID__)
		#define MUL_PLTFM_OS_ANDROID 1
		#define MUL_PLTFM_OS_NAME "android"
	#else
		#define MUL_PLTFM_OS_NAME "linux"
	#endif

#elif defined(__APPLE__) && defined(__MACH__)
	#define MUL_PLTFM_OS_UNIX 1
	#define MUL_PLTFM_OS_APPLE 1
	#define MUL_PLTFM_OS_NAME "apple"

	#include <TargetConditionals.h>
	#if TARGET_OS_IPHONE
		#define MUL_PLTFM_OS_IOS 1
	#elif TARGET_OS_MAC
		#define MUL_PLTFM_OS_MACOS 1
	#endif

#elif defined(__CYGWIN__)
	#define MUL_PLTFM_OS_UNIX 1
	#define MUL_PLTFM_OS_WIN 1
	#define MUL_PLTFM_OS_CYGWIN 1
	#define MUL_PLTFM_OS_NAME "cygwin"

#elif defined(_WIN32) || defined(_WIN64)
	#define MUL_PLTFM_OS_WIN 1
	#define MUL_PLTFM_OS_NAME "win"

	#if defined(__MINGW32__) || defined(__MINGW64__)
		#define MUL_PLTFM_OS_MINGW 1
	#endif

#elif defined(__QNX__) || defined(__QNXNTO__)
	#define MUL_PLTFM_OS_UNIX 1
	#define MUL_PLTFM_OS_QNX 1
	#define MUL_PLTFM_OS_NAME "qnx"
	#define MUL_PLTFM_OS_RTOS 1

#elif defined(__VXWORKS__) || defined(__vxworks)
	#define MUL_PLTFM_OS_VXWORKS 1
	#define MUL_PLTFM_OS_NAME "vxworks"
	#define MUL_PLTFM_OS_RTOS 1

#elif defined(__ZEPHYR__)
	#define MUL_PLTFM_OS_ZEPHYR 1
	#define MUL_PLTFM_OS_NAME "zephyr"
	#define MUL_PLTFM_OS_RTOS 1

#elif defined(__FREERTOS__) || defined(FREERTOS) || defined(INC_FREERTOS_H)
	#define MUL_PLTFM_OS_FREERTOS 1
	#define MUL_PLTFM_OS_NAME "freertos"
	#define MUL_PLTFM_OS_RTOS 1

#elif defined(__NUTTX__)
	#define MUL_PLTFM_OS_NUTTX 1
	#define MUL_PLTFM_OS_NAME "nuttx"
	#define MUL_PLTFM_OS_RTOS 1

#elif defined(__FreeBSD__)
	#define MUL_PLTFM_OS_UNIX 1
	#define MUL_PLTFM_OS_BSD 1
	#define MUL_PLTFM_OS_FREEBSD 1
	#define MUL_PLTFM_OS_NAME "freebsd"

#elif defined(__NetBSD__)
	#define MUL_PLTFM_OS_UNIX 1
	#define MUL_PLTFM_OS_BSD 1
	#define MUL_PLTFM_OS_NETBSD 1
	#define MUL_PLTFM_OS_NAME "netbsd"

#elif defined(__OpenBSD__)
	#define MUL_PLTFM_OS_UNIX 1
	#define MUL_PLTFM_OS_BSD 1
	#define MUL_PLTFM_OS_OPENBSD 1
	#define MUL_PLTFM_OS_NAME "openbsd"

#elif defined(__EMSCRIPTEN__)
	#define MUL_PLTFM_OS_EMSCRIPTEN 1
	#define MUL_PLTFM_OS_NAME "emscripten"

#elif defined(__unix__) || defined(__unix)
	#define MUL_PLTFM_OS_UNIX 1
	#define MUL_PLTFM_OS_NAME "unix"

// Bare-metal detection: typically indicated by absence of OS or explicit sentinel
#elif defined(__BARE_METAL__) || defined(BARE_METAL)
	#define MUL_PLTFM_OS_BARE_METAL 1
	#define MUL_PLTFM_OS_NAME "bare_metal"

#else
	#define MUL_PLTFM_OS_UNKNOWN 1
	#define MUL_PLTFM_OS_NAME "unknown"
#endif

#endif // MUL_PLTFM_EXPLICIT_CFG

// ============================================================================
// Validation
// ============================================================================

#if !defined(MUL_PLTFM_ARCH_BIT_32) && !defined(MUL_PLTFM_ARCH_BIT_64)
	#error "MUL: Platform word width could not be determined."
#endif

#if !defined(MUL_PLTFM_ARCH_BIT_LEN)
	#error "MUL: Platform bit length (MUL_PLTFM_ARCH_BIT_LEN) not defined."
#endif

#endif // MUL_BASE_XP_PLATFORM_H_
