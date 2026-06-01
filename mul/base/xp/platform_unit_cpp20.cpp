/*
@file platform_unit_cpp20.cpp

Unit tests for platform.hpp - C++20 features.
Tests concepts available in C++20+.
*/

#include "mul/base/xp/platform.hpp"
#include "mul/base/ku_main.h"
#include "mul/base/simp_unit.h"

// Helper macros not in simp_unit.h
#define TEST_FALSE(expr) TEST_TRUE(!(expr))
#define TEST_GT(a, b) TEST_TRUE((a) > (b))
#define TEST_GE(a, b) TEST_TRUE((a) >= (b))

// Verify we're compiling with C++20
static_assert(__cplusplus >= 202002L, "This test requires C++20 or later");
static_assert(MUL_PLTFM_CPP_STD >= 20, "MUL_PLTFM_CPP_STD should be >= 20");

using mul::Platform;
using namespace mul::plat;

TEST_PREPARE(eMulUtContinueOnFail);

// ============================================================================
// Concept Tests - Compile-time verification
// ============================================================================

// These static_asserts verify concepts work at compile time
static_assert(IsCompiler_c<Platform::compiler>, "IsCompiler_c should match current Platform::compiler");
static_assert(IsOs_c<Platform::os>, "IsOs_c should match current OS");
static_assert(IsCpuArch_c<Platform::cpuArch>, "IsCpuArch_c should match current CPU");
static_assert(IsStdlib_c<Platform::stdlib>, "IsStdlib_c should match current Platform::stdlib");

// Endianness concepts
static_assert(LittleEndian_c<void> || BigEndian_c<void>,
		"Must be little or big endian");
static_assert(!(LittleEndian_c<void> && BigEndian_c<void>),
		"Cannot be both little and big endian");

// Architecture concepts
static_assert(Is64Bit_c<void> || Is32Bit_c<void>, "Must be 32 or 64 bit");
static_assert(!(Is64Bit_c<void> && Is32Bit_c<void>), "Cannot be both 32 and 64 bit");

// ============================================================================
// Concept-constrained function tests
// ============================================================================

// Example: functions constrained by platform concepts

template<typename T>
requires LittleEndian_c<T>
constexpr int getEndianValue() { return 1; }

template<typename T>
requires BigEndian_c<T>
constexpr int getEndianValue() { return 2; }

template<typename T>
requires Is64Bit_c<T>
constexpr int getBitValue() { return 64; }

template<typename T>
requires Is32Bit_c<T>
constexpr int getBitValue() { return 32; }

TEST_FN(test_endianness_concepts,
	// Should be able to call concept-constrained functions
	int endianVal = getEndianValue<void>();
#if MUL_PLTFM_ARCH_LITTLE_ENDIAN
	TEST_EQ(1, endianVal);
#else
	TEST_EQ(2, endianVal);
#endif
)

TEST_FN(test_bitlen_concepts,
	// Should be able to call concept-constrained functions
	int bitVal = getBitValue<void>();
	TEST_EQ(MUL_PLTFM_ARCH_BIT_LEN, bitVal);
)

// ============================================================================
// IsCompiler_c Tests
// ============================================================================

template<Compiler C>
requires IsCompiler_c<C>
constexpr bool checkCurrentCompiler() { return true; }

template<Compiler C>
requires (!IsCompiler_c<C>)
constexpr bool checkCurrentCompiler() { return false; }

TEST_FN(test_compiler_concepts,
#if MUL_PLTFM_COMPILER_GCC
	TEST_TRUE(checkCurrentCompiler<Compiler::gcc>());
	TEST_FALSE(checkCurrentCompiler<Compiler::clang>());
	TEST_FALSE(checkCurrentCompiler<Compiler::msvc>());
	TEST_FALSE(checkCurrentCompiler<Compiler::unknown>());
#elif MUL_PLTFM_COMPILER_CLANG
	TEST_FALSE(checkCurrentCompiler<Compiler::gcc>());
	TEST_TRUE(checkCurrentCompiler<Compiler::clang>());
	TEST_FALSE(checkCurrentCompiler<Compiler::msvc>());
	TEST_FALSE(checkCurrentCompiler<Compiler::unknown>());
#elif MUL_PLTFM_COMPILER_MSVC
	TEST_FALSE(checkCurrentCompiler<Compiler::gcc>());
	TEST_FALSE(checkCurrentCompiler<Compiler::clang>());
	TEST_TRUE(checkCurrentCompiler<Compiler::msvc>());
	TEST_FALSE(checkCurrentCompiler<Compiler::unknown>());
#else
	// Unknown Platform::compiler - verify none of the known compilers match
	TEST_FALSE(checkCurrentCompiler<Compiler::gcc>());
	TEST_FALSE(checkCurrentCompiler<Compiler::clang>());
	TEST_FALSE(checkCurrentCompiler<Compiler::msvc>());
	TEST_TRUE(checkCurrentCompiler<Compiler::unknown>());
#endif
)

// ============================================================================
// IsOs_c Tests
// ============================================================================

template<Os O>
requires IsOs_c<O>
constexpr bool checkCurrentOs() { return true; }

template<Os O>
requires (!IsOs_c<O>)
constexpr bool checkCurrentOs() { return false; }

TEST_FN(test_os_concepts,
#if defined(MUL_PLTFM_OS_LINUX) && !defined(MUL_PLTFM_OS_LINUX_KERNEL) && !defined(MUL_PLTFM_OS_ANDROID)
	TEST_TRUE(checkCurrentOs<Os::linuxOs>());
	TEST_FALSE(checkCurrentOs<Os::windows>());
	TEST_FALSE(checkCurrentOs<Os::macOs>());
#elif defined(MUL_PLTFM_OS_ANDROID)
	TEST_TRUE(checkCurrentOs<Os::android>());
	TEST_FALSE(checkCurrentOs<Os::linuxOs>());
	TEST_FALSE(checkCurrentOs<Os::windows>());
#elif defined(MUL_PLTFM_OS_CYGWIN)
	TEST_TRUE(checkCurrentOs<Os::cygwin>());
	TEST_FALSE(checkCurrentOs<Os::linuxOs>());
	TEST_FALSE(checkCurrentOs<Os::windows>());
#elif defined(MUL_PLTFM_OS_WIN)
	TEST_FALSE(checkCurrentOs<Os::linuxOs>());
	TEST_TRUE(checkCurrentOs<Os::windows>());
	TEST_FALSE(checkCurrentOs<Os::macOs>());
#elif defined(MUL_PLTFM_OS_MACOS)
	TEST_FALSE(checkCurrentOs<Os::linuxOs>());
	TEST_FALSE(checkCurrentOs<Os::windows>());
	TEST_TRUE(checkCurrentOs<Os::macOs>());
#endif
)

// ============================================================================
// IsCpuArch_c Tests
// ============================================================================

template<CpuArch A>
requires IsCpuArch_c<A>
constexpr bool checkCurrentArch() { return true; }

template<CpuArch A>
requires (!IsCpuArch_c<A>)
constexpr bool checkCurrentArch() { return false; }

TEST_FN(test_cpuarch_concepts,
#if defined(MUL_PLTFM_CPU_X86_64)
	TEST_TRUE(checkCurrentArch<CpuArch::x86_64>());
	TEST_FALSE(checkCurrentArch<CpuArch::x86>());
	TEST_FALSE(checkCurrentArch<CpuArch::arm64>());
#elif defined(MUL_PLTFM_CPU_X86)
	TEST_FALSE(checkCurrentArch<CpuArch::x86_64>());
	TEST_TRUE(checkCurrentArch<CpuArch::x86>());
	TEST_FALSE(checkCurrentArch<CpuArch::arm64>());
#elif defined(MUL_PLTFM_CPU_ARM64)
	TEST_FALSE(checkCurrentArch<CpuArch::x86_64>());
	TEST_FALSE(checkCurrentArch<CpuArch::x86>());
	TEST_TRUE(checkCurrentArch<CpuArch::arm64>());
#endif
)

// ============================================================================
// Unix/RTOS Concept Tests
// ============================================================================

template<typename T>
requires IsUnix_c<T>
constexpr bool isUnixPlatform() { return true; }

template<typename T>
requires (!IsUnix_c<T>)
constexpr bool isUnixPlatform() { return false; }

template<typename T>
requires IsRtos_c<T>
constexpr bool isRtosPlatform() { return true; }

template<typename T>
requires (!IsRtos_c<T>)
constexpr bool isRtosPlatform() { return false; }

TEST_FN(test_unix_rtos_concepts,
#if defined(MUL_PLTFM_OS_UNIX)
	TEST_TRUE(isUnixPlatform<void>());
#else
	TEST_FALSE(isUnixPlatform<void>());
#endif

#if defined(MUL_PLTFM_OS_RTOS)
	TEST_TRUE(isRtosPlatform<void>());
#else
	TEST_FALSE(isRtosPlatform<void>());
#endif
)

// ============================================================================
// Main
// ============================================================================

KU_MAIN({
	RUN_TEST(test_endianness_concepts, eMulUtContinueOnFail);
	RUN_TEST(test_bitlen_concepts, eMulUtContinueOnFail);
	RUN_TEST(test_compiler_concepts, eMulUtContinueOnFail);
	RUN_TEST(test_os_concepts, eMulUtContinueOnFail);
	RUN_TEST(test_cpuarch_concepts, eMulUtContinueOnFail);
	RUN_TEST(test_unix_rtos_concepts, eMulUtContinueOnFail);

	TEST_DONE();
})
