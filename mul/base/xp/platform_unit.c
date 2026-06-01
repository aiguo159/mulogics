/*
@file platform_unit.c

Unit tests for platform.h macros.
*/

#include "mul/base/xp/platform.h"
#include "mul/base/ku_main.h"
#include "mul/base/simp_unit.h"

#include <stdint.h>
#include <string.h>

// Helper macros not in simp_unit.h
#define TEST_FALSE(expr) TEST_TRUE(!(expr))
#define TEST_GT(a, b) TEST_TRUE((a) > (b))
#define TEST_GE(a, b) TEST_TRUE((a) >= (b))
#define TEST_LT(a, b) TEST_TRUE((a) < (b))
#define TEST_LE(a, b) TEST_TRUE((a) <= (b))

TEST_PREPARE(eMulUtContinueOnFail);

// ============================================================================
// Compiler Detection Tests
// ============================================================================

TEST_FN(test_compiler_detection,
	// Exactly one compiler should be defined
	int compilerCount = 0;
#if defined(MUL_PLTFM_COMPILER_GCC)
	++compilerCount;
#endif
#if defined(MUL_PLTFM_COMPILER_CLANG)
	++compilerCount;
#endif
#if defined(MUL_PLTFM_COMPILER_MSVC)
	++compilerCount;
#endif
#if defined(MUL_PLTFM_COMPILER_UNKNOWN)
	++compilerCount;
#endif
	TEST_EQ(1, compilerCount);

	// Compiler name must be defined
	TEST_NE(0, (int)MUL_PLTFM_COMPILER_NAME[0]);

	// Compiler version must be non-negative
	TEST_GE(MUL_PLTFM_COMPILER_VERSION, 0);
)

#if defined(MUL_PLTFM_COMPILER_CLANG)
TEST_FN(test_clang_variant,
	// If clang, exactly one variant should be defined
	int variantCount = 0;
#if defined(MUL_PLTFM_CLANG_VARIANT_APPLE)
	++variantCount;
#endif
#if defined(MUL_PLTFM_CLANG_VARIANT_ANDROID)
	++variantCount;
#endif
#if defined(MUL_PLTFM_CLANG_VARIANT_EMSCRIPTEN)
	++variantCount;
#endif
#if defined(MUL_PLTFM_CLANG_VARIANT_UPSTREAM)
	++variantCount;
#endif
	TEST_EQ(1, variantCount);

	// Variant name must be defined
	TEST_NE(0, (int)MUL_PLTFM_CLANG_VARIANT[0]);
)
#endif

// ============================================================================
// C Standard Detection Tests
// ============================================================================

TEST_FN(test_c_standard,
	// C standard must be one of the known values
	int cStd = MUL_PLTFM_C_STD;
	TEST_TRUE(cStd == 0 || cStd == 89 || cStd == 94 || cStd == 99 ||
			cStd == 11 || cStd == 17 || cStd == 23);
)

// ============================================================================
// Endianness Detection Tests
// ============================================================================

TEST_FN(test_endianness,
	// Exactly one endianness should be defined
	int endianCount = 0;
#if defined(MUL_PLTFM_ARCH_LITTLE_ENDIAN)
	++endianCount;
#endif
#if defined(MUL_PLTFM_ARCH_BIG_ENDIAN)
	++endianCount;
#endif
	TEST_EQ(1, endianCount);
)

TEST_FN(test_endianness_runtime_verify,
	// Runtime verification of endianness detection
	union {
		uint32_t u32;
		uint8_t bytes[4];
	} test;
	test.u32 = 0x01020304u;

#if MUL_PLTFM_ARCH_LITTLE_ENDIAN
	// Little-endian: LSB first
	TEST_EQ(0x04, test.bytes[0]);
	TEST_EQ(0x03, test.bytes[1]);
	TEST_EQ(0x02, test.bytes[2]);
	TEST_EQ(0x01, test.bytes[3]);
#else
	// Big-endian: MSB first
	TEST_EQ(0x01, test.bytes[0]);
	TEST_EQ(0x02, test.bytes[1]);
	TEST_EQ(0x03, test.bytes[2]);
	TEST_EQ(0x04, test.bytes[3]);
#endif
)

// ============================================================================
// CPU Architecture Tests
// ============================================================================

TEST_FN(test_cpu_architecture,
	// Exactly one CPU architecture should be defined
	int cpuCount = 0;
#if defined(MUL_PLTFM_CPU_X86_64)
	++cpuCount;
#endif
#if defined(MUL_PLTFM_CPU_X86)
	++cpuCount;
#endif
#if defined(MUL_PLTFM_CPU_ARM64)
	++cpuCount;
#endif
#if defined(MUL_PLTFM_CPU_ARM)
	++cpuCount;
#endif
#if defined(MUL_PLTFM_CPU_RISCV64)
	++cpuCount;
#endif
#if defined(MUL_PLTFM_CPU_RISCV32)
	++cpuCount;
#endif
#if defined(MUL_PLTFM_CPU_MIPS64)
	++cpuCount;
#endif
#if defined(MUL_PLTFM_CPU_MIPS)
	++cpuCount;
#endif
#if defined(MUL_PLTFM_CPU_WASM64)
	++cpuCount;
#endif
#if defined(MUL_PLTFM_CPU_WASM32)
	++cpuCount;
#endif
#if defined(MUL_PLTFM_CPU_UNKNOWN)
	++cpuCount;
#endif
	TEST_EQ(1, cpuCount);

	// CPU arch name must be defined
	TEST_NE(0, (int)MUL_PLTFM_CPU_ARCH[0]);
)

TEST_FN(test_arch_bit_length,
	// Bit length must be 32 or 64
	TEST_TRUE(MUL_PLTFM_ARCH_BIT_LEN == 32 || MUL_PLTFM_ARCH_BIT_LEN == 64);

	// Consistency with ARCH_BIT_32/64 macros
#if defined(MUL_PLTFM_ARCH_BIT_64)
	TEST_EQ(64, MUL_PLTFM_ARCH_BIT_LEN);
#elif defined(MUL_PLTFM_ARCH_BIT_32)
	TEST_EQ(32, MUL_PLTFM_ARCH_BIT_LEN);
#endif

	// sizeof(void*) should match
	TEST_EQ((int)(sizeof(void*) * 8), MUL_PLTFM_ARCH_BIT_LEN);
)

// ============================================================================
// OS Detection Tests
// ============================================================================

TEST_FN(test_os_detection,
	// At least one OS should be defined (or unknown)
	int osCount = 0;
#if defined(MUL_PLTFM_OS_LINUX)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_LINUX_KERNEL)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_MACOS)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_IOS)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_WIN)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_ANDROID)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_FREEBSD)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_NETBSD)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_OPENBSD)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_QNX)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_VXWORKS)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_ZEPHYR)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_FREERTOS)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_NUTTX)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_EMSCRIPTEN)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_BARE_METAL)
	++osCount;
#endif
#if defined(MUL_PLTFM_OS_UNKNOWN)
	++osCount;
#endif
	// Use TEST_GE because Android defines both MUL_PLTFM_OS_LINUX and
	// MUL_PLTFM_OS_ANDROID, giving osCount == 2.
	TEST_GE(osCount, 1);

	// OS name must be defined
	TEST_NE(0, (int)MUL_PLTFM_OS_NAME[0]);
)

TEST_FN(test_os_unix_flag,
	// If any Unix-like OS is detected, MUL_PLTFM_OS_UNIX should be defined
#if defined(MUL_PLTFM_OS_LINUX) || defined(MUL_PLTFM_OS_MACOS) || \
		defined(MUL_PLTFM_OS_FREEBSD) || defined(MUL_PLTFM_OS_NETBSD) || \
		defined(MUL_PLTFM_OS_OPENBSD) || defined(MUL_PLTFM_OS_ANDROID) || \
		defined(MUL_PLTFM_OS_QNX) || defined(MUL_PLTFM_OS_CYGWIN)
	TEST_TRUE(MUL_PLTFM_OS_UNIX == 1);
#endif

	// Negative assertion: non-Unix platforms should not have UNIX flag
	// (except Cygwin which sets both WIN and UNIX)
#if defined(MUL_PLTFM_OS_WIN) && !defined(MUL_PLTFM_OS_CYGWIN)
	#if defined(MUL_PLTFM_OS_UNIX)
		TEST_TRUE(0 && "Windows should not have MUL_PLTFM_OS_UNIX set");
	#else
		TEST_TRUE(1); // Correctly no UNIX flag on Windows
	#endif
#endif
)

TEST_FN(test_os_rtos_flag,
	// If any RTOS is detected, MUL_PLTFM_OS_RTOS should be defined
#if defined(MUL_PLTFM_OS_FREERTOS) || defined(MUL_PLTFM_OS_ZEPHYR) || \
		defined(MUL_PLTFM_OS_NUTTX) || defined(MUL_PLTFM_OS_VXWORKS) || \
		defined(MUL_PLTFM_OS_QNX)
	TEST_TRUE(MUL_PLTFM_OS_RTOS == 1);
#else
	TEST_PASS("MUL_PLTFM_OS_RTOS is not set, which is expected for non-RTOS "
		"platforms");
#endif
)

// ============================================================================
// Macro Consistency Tests
// ============================================================================

TEST_FN(test_macro_string_consistency,
	// All name macros should be non-empty strings
	TEST_GT((int)strlen(MUL_PLTFM_COMPILER_NAME), 0);
	TEST_GT((int)strlen(MUL_PLTFM_CPU_ARCH), 0);
	TEST_GT((int)strlen(MUL_PLTFM_OS_NAME), 0);
)

// ============================================================================
// Main
// ============================================================================

KU_MAIN({
	RUN_TEST(test_compiler_detection, eMulUtContinueOnFail);
#if defined(MUL_PLTFM_COMPILER_CLANG)
	RUN_TEST(test_clang_variant, eMulUtContinueOnFail);
#endif
	RUN_TEST(test_c_standard, eMulUtContinueOnFail);
	RUN_TEST(test_endianness, eMulUtContinueOnFail);
	RUN_TEST(test_endianness_runtime_verify, eMulUtContinueOnFail);
	RUN_TEST(test_cpu_architecture, eMulUtContinueOnFail);
	RUN_TEST(test_arch_bit_length, eMulUtContinueOnFail);
	RUN_TEST(test_os_detection, eMulUtContinueOnFail);
	RUN_TEST(test_os_unix_flag, eMulUtContinueOnFail);
	RUN_TEST(test_os_rtos_flag, eMulUtContinueOnFail);
	RUN_TEST(test_macro_string_consistency, eMulUtContinueOnFail);

	TEST_DONE();
})
