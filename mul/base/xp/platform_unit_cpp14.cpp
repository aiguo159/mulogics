/*
@file platform_unit_cpp14.cpp

Unit tests for platform.hpp - C++14 features.
Tests is_XX_v type traits available in C++14+.
*/

#include "mul/base/xp/platform.hpp"
#include "mul/base/ku_main.h"
#include "mul/base/simp_unit.h"

// Helper macros not in simp_unit.h
#define TEST_FALSE(expr) TEST_TRUE(!(expr))
#define TEST_GT(a, b) TEST_TRUE((a) > (b))
#define TEST_GE(a, b) TEST_TRUE((a) >= (b))

// Verify we're compiling with C++14
static_assert(__cplusplus >= 201402L, "This test requires C++14 or later");
static_assert(MUL_PLTFM_CPP_STD >= 14, "MUL_PLTFM_CPP_STD should be >= 14");

using mul::Platform;
using namespace mul::plat;

TEST_PREPARE(eMulUtContinueOnFail);

// ============================================================================
// Compiler Type Trait Tests
// ============================================================================

TEST_FN(test_compiler_traits,
	// Platform::isCompiler_v<> should work
	TEST_TRUE(Platform::isCompiler_v<Platform::compiler>);

	// Exactly one should be true
	int count = 0;
	if (Platform::isGcc_v) ++count;
	if (Platform::isClang_v) ++count;
	if (Platform::isMsvc_v) ++count;
	if (Platform::compiler == Compiler::unknown) ++count;
	TEST_EQ(1, count);

	// Should match enum
#if MUL_PLTFM_COMPILER_GCC
	TEST_TRUE(Platform::isGcc_v);
	TEST_FALSE(Platform::isClang_v);
	TEST_FALSE(Platform::isMsvc_v);
#elif MUL_PLTFM_COMPILER_CLANG
	TEST_FALSE(Platform::isGcc_v);
	TEST_TRUE(Platform::isClang_v);
	TEST_FALSE(Platform::isMsvc_v);
#elif MUL_PLTFM_COMPILER_MSVC
	TEST_FALSE(Platform::isGcc_v);
	TEST_FALSE(Platform::isClang_v);
	TEST_TRUE(Platform::isMsvc_v);
#endif
)

// ============================================================================
// OS Type Trait Tests
// ============================================================================

TEST_FN(test_os_traits,
	// Platform::isOs_v<> should work
	TEST_TRUE(Platform::isOs_v<Platform::os>);

	// Should match enum
#if defined(MUL_PLTFM_OS_LINUX) && !defined(MUL_PLTFM_OS_LINUX_KERNEL) && !defined(MUL_PLTFM_OS_ANDROID)
	TEST_TRUE(Platform::isLinux_v);
	TEST_FALSE(Platform::isWindows_v);
	TEST_FALSE(Platform::isMacOs_v);
#elif defined(MUL_PLTFM_OS_ANDROID)
	TEST_TRUE(Platform::isAndroid_v);
	TEST_FALSE(Platform::isLinux_v);
	TEST_FALSE(Platform::isWindows_v);
#elif defined(MUL_PLTFM_OS_CYGWIN)
	TEST_TRUE(Platform::isCygwin_v);
	TEST_FALSE(Platform::isLinux_v);
	TEST_FALSE(Platform::isWindows_v);
#elif defined(MUL_PLTFM_OS_WIN)
	TEST_FALSE(Platform::isLinux_v);
	TEST_TRUE(Platform::isWindows_v);
	TEST_FALSE(Platform::isMacOs_v);
#elif defined(MUL_PLTFM_OS_MACOS)
	TEST_FALSE(Platform::isLinux_v);
	TEST_FALSE(Platform::isWindows_v);
	TEST_TRUE(Platform::isMacOs_v);
#endif

	// Platform::isLinuxKernel_v should match
#if defined(MUL_PLTFM_OS_LINUX_KERNEL)
	TEST_TRUE(Platform::isLinuxKernel_v);
#else
	TEST_FALSE(Platform::isLinuxKernel_v);
#endif
)

// ============================================================================
// CPU Architecture Type Trait Tests
// ============================================================================

TEST_FN(test_cpu_traits,
	// Platform::isCpuArch_v<> should work
	TEST_TRUE(Platform::isCpuArch_v<Platform::cpuArch>);

	// Should match enum
#if defined(MUL_PLTFM_CPU_X86_64)
	TEST_TRUE(Platform::isX86_64_v);
	TEST_FALSE(Platform::isX86_v);
	TEST_FALSE(Platform::isArm_v);
	TEST_FALSE(Platform::isArm64_v);
#elif defined(MUL_PLTFM_CPU_X86)
	TEST_FALSE(Platform::isX86_64_v);
	TEST_TRUE(Platform::isX86_v);
	TEST_FALSE(Platform::isArm_v);
	TEST_FALSE(Platform::isArm64_v);
#elif defined(MUL_PLTFM_CPU_ARM64)
	TEST_FALSE(Platform::isX86_64_v);
	TEST_FALSE(Platform::isX86_v);
	TEST_FALSE(Platform::isArm_v);
	TEST_TRUE(Platform::isArm64_v);
#elif defined(MUL_PLTFM_CPU_ARM)
	TEST_FALSE(Platform::isX86_64_v);
	TEST_FALSE(Platform::isX86_v);
	TEST_TRUE(Platform::isArm_v);
	TEST_FALSE(Platform::isArm64_v);
#endif
)

// ============================================================================
// Stdlib Type Trait Tests
// ============================================================================

TEST_FN(test_stdlib_traits,
	// Platform::isStdlib_v<> should work
	TEST_TRUE(Platform::isStdlib_v<Platform::stdlib>);

	// Should match enum
#if defined(MUL_PLTFM_STDLIB_LIBCPP)
	TEST_TRUE(Platform::isLibcpp_v);
	TEST_FALSE(Platform::isLibstdcpp_v);
	TEST_FALSE(Platform::isMsvcStl_v);
#elif defined(MUL_PLTFM_STDLIB_LIBSTDCPP)
	TEST_FALSE(Platform::isLibcpp_v);
	TEST_TRUE(Platform::isLibstdcpp_v);
	TEST_FALSE(Platform::isMsvcStl_v);
#elif defined(MUL_PLTFM_STDLIB_MSVC)
	TEST_FALSE(Platform::isLibcpp_v);
	TEST_FALSE(Platform::isLibstdcpp_v);
	TEST_TRUE(Platform::isMsvcStl_v);
#endif
)

// ============================================================================
// Architecture Property Type Trait Tests
// ============================================================================

TEST_FN(test_arch_property_traits,
	// Endianness traits should match constexpr values
	TEST_EQ(Platform::isLittleEndian, Platform::isLittleEndian_v);
	TEST_EQ(Platform::isBigEndian, Platform::isBigEndian_v);

	// Bit length traits should match
	TEST_EQ((Platform::archBitLen == 64), Platform::is64Bit_v);
	TEST_EQ((Platform::archBitLen == 32), Platform::is32Bit_v);

	// Exactly one should be true
	TEST_TRUE(Platform::is64Bit_v != Platform::is32Bit_v);

	// Unix and RTOS traits should match
	TEST_EQ(Platform::isUnix, Platform::isUnix_v);
	TEST_EQ(Platform::isRtos, Platform::isRtos_v);
)

// ============================================================================
// Compile-time Static Asserts
// ============================================================================

// These verify compile-time behavior
static_assert(Platform::isCompiler_v<Platform::compiler>, "Platform::isCompiler_v should work");
static_assert(Platform::isOs_v<Platform::os>, "Platform::isOs_v should work");
static_assert(Platform::isCpuArch_v<Platform::cpuArch>, "Platform::isCpuArch_v should work");
static_assert(Platform::isStdlib_v<Platform::stdlib>, "Platform::isStdlib_v should work");

static_assert(Platform::is64Bit_v || Platform::is32Bit_v, "Must be 32 or 64 bit");
static_assert(Platform::is64Bit_v != Platform::is32Bit_v, "Cannot be both 32 and 64 bit");
static_assert(Platform::isLittleEndian_v || Platform::isBigEndian_v, "Must have endianness");
static_assert(Platform::isLittleEndian_v != Platform::isBigEndian_v, "Cannot be both endianness");

// ============================================================================
// Main
// ============================================================================

KU_MAIN({
	RUN_TEST(test_compiler_traits, eMulUtContinueOnFail);
	RUN_TEST(test_os_traits, eMulUtContinueOnFail);
	RUN_TEST(test_cpu_traits, eMulUtContinueOnFail);
	RUN_TEST(test_stdlib_traits, eMulUtContinueOnFail);
	RUN_TEST(test_arch_property_traits, eMulUtContinueOnFail);

	TEST_DONE();
})
