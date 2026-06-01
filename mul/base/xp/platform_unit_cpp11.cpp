/*
@file platform_unit_cpp11.cpp

Unit tests for platform.hpp - C++11 features.
Tests enums and constexpr values available in C++11.
*/

#include "mul/base/xp/platform.hpp"
#include "mul/base/ku_main.h"
#include "mul/base/simp_unit.h"

#include <cstring>

// Helper macros not in simp_unit.h
#define TEST_FALSE(expr) TEST_TRUE(!(expr))
#define TEST_GT(a, b) TEST_TRUE((a) > (b))
#define TEST_GE(a, b) TEST_TRUE((a) >= (b))

// Verify we're compiling with C++11
static_assert(__cplusplus >= 201103L, "This test requires C++11 or later");
static_assert(MUL_PLTFM_CPP_STD >= 11, "MUL_PLTFM_CPP_STD should be >= 11");

using mul::Platform;
using namespace mul::plat;

TEST_PREPARE(eMulUtContinueOnFail);

// ============================================================================
// C++ Standard Detection Tests
// ============================================================================

TEST_FN(test_cpp_standard_macro,
	// MUL_PLTFM_CPP_STD should be one of known values
	int cppStdMacro = MUL_PLTFM_CPP_STD;
	TEST_TRUE(cppStdMacro == 3 || cppStdMacro == 11 || cppStdMacro == 14 ||
			cppStdMacro == 17 || cppStdMacro == 20 || cppStdMacro == 23 ||
			cppStdMacro == 26);
)

TEST_FN(test_cpp_standard_constexpr,
	// Platform::cppStd constexpr should match macro
	TEST_EQ(MUL_PLTFM_CPP_STD, Platform::cppStd);
)

// ============================================================================
// Stdlib Detection Tests
// ============================================================================

TEST_FN(test_stdlib_detection,
	// Exactly one Platform::stdlib should be defined
	int stdlibCount = 0;
#if defined(MUL_PLTFM_STDLIB_LIBCPP)
	++stdlibCount;
#endif
#if defined(MUL_PLTFM_STDLIB_LIBSTDCPP)
	++stdlibCount;
#endif
#if defined(MUL_PLTFM_STDLIB_MSVC)
	++stdlibCount;
#endif
#if defined(MUL_PLTFM_STDLIB_UNKNOWN)
	++stdlibCount;
#endif
	TEST_EQ(1, stdlibCount);

	// Stdlib name macro must be non-empty
	TEST_GT((int)strlen(MUL_PLTFM_STDLIB_NAME), 0);
)

// ============================================================================
// Enum Tests
// ============================================================================

TEST_FN(test_compiler_enum,
	// Platform::compiler constexpr should be valid
	TEST_TRUE(Platform::compiler == Compiler::gcc ||
			Platform::compiler == Compiler::clang ||
			Platform::compiler == Compiler::msvc ||
			Platform::compiler == Compiler::unknown);

	// Verify it matches the macro
#if MUL_PLTFM_COMPILER_GCC
	TEST_TRUE(Platform::compiler == Compiler::gcc);
#elif MUL_PLTFM_COMPILER_CLANG
	TEST_TRUE(Platform::compiler == Compiler::clang);
#elif MUL_PLTFM_COMPILER_MSVC
	TEST_TRUE(Platform::compiler == Compiler::msvc);
#else
	TEST_TRUE(Platform::compiler == Compiler::unknown);
#endif
)

TEST_FN(test_cpuarch_enum,
	// Platform::cpuArch constexpr should be valid
	bool validCpu = (Platform::cpuArch == CpuArch::x86 ||
			Platform::cpuArch == CpuArch::x86_64 ||
			Platform::cpuArch == CpuArch::arm ||
			Platform::cpuArch == CpuArch::arm64 ||
			Platform::cpuArch == CpuArch::riscv32 ||
			Platform::cpuArch == CpuArch::riscv64 ||
			Platform::cpuArch == CpuArch::mips ||
			Platform::cpuArch == CpuArch::mips64 ||
			Platform::cpuArch == CpuArch::wasm32 ||
			Platform::cpuArch == CpuArch::wasm64 ||
			Platform::cpuArch == CpuArch::unknown);
	TEST_TRUE(validCpu);

	// Verify it matches the macro
#if defined(MUL_PLTFM_CPU_X86_64)
	TEST_TRUE(Platform::cpuArch == CpuArch::x86_64);
#elif defined(MUL_PLTFM_CPU_X86)
	TEST_TRUE(Platform::cpuArch == CpuArch::x86);
#elif defined(MUL_PLTFM_CPU_ARM64)
	TEST_TRUE(Platform::cpuArch == CpuArch::arm64);
#elif defined(MUL_PLTFM_CPU_ARM)
	TEST_TRUE(Platform::cpuArch == CpuArch::arm);
#elif defined(MUL_PLTFM_CPU_RISCV64)
	TEST_TRUE(Platform::cpuArch == CpuArch::riscv64);
#elif defined(MUL_PLTFM_CPU_RISCV32)
	TEST_TRUE(Platform::cpuArch == CpuArch::riscv32);
#elif defined(MUL_PLTFM_CPU_MIPS64)
	TEST_TRUE(Platform::cpuArch == CpuArch::mips64);
#elif defined(MUL_PLTFM_CPU_MIPS)
	TEST_TRUE(Platform::cpuArch == CpuArch::mips);
#elif defined(MUL_PLTFM_CPU_WASM64)
	TEST_TRUE(Platform::cpuArch == CpuArch::wasm64);
#elif defined(MUL_PLTFM_CPU_WASM32)
	TEST_TRUE(Platform::cpuArch == CpuArch::wasm32);
#else
	TEST_TRUE(Platform::cpuArch == CpuArch::unknown);
#endif
)

TEST_FN(test_os_enum,
	// Platform::os constexpr should be valid
	bool validOs = (Platform::os == Os::linuxOs ||
			Platform::os == Os::macOs ||
			Platform::os == Os::iOs ||
			Platform::os == Os::windows ||
			Platform::os == Os::cygwin ||
			Platform::os == Os::android ||
			Platform::os == Os::freeBsd ||
			Platform::os == Os::netBsd ||
			Platform::os == Os::openBsd ||
			Platform::os == Os::qnx ||
			Platform::os == Os::vxWorks ||
			Platform::os == Os::zephyr ||
			Platform::os == Os::freeRtos ||
			Platform::os == Os::nuttX ||
			Platform::os == Os::emscripten ||
			Platform::os == Os::linuxKernel ||
			Platform::os == Os::bareMetal ||
			Platform::os == Os::unknown);
	TEST_TRUE(validOs);

	// Verify it matches the macro
#if defined(MUL_PLTFM_OS_LINUX) && !defined(MUL_PLTFM_OS_LINUX_KERNEL) && !defined(MUL_PLTFM_OS_ANDROID)
	TEST_TRUE(Platform::os == Os::linuxOs);
#elif defined(MUL_PLTFM_OS_ANDROID)
	TEST_TRUE(Platform::os == Os::android);
#elif defined(MUL_PLTFM_OS_MACOS)
	TEST_TRUE(Platform::os == Os::macOs);
#elif defined(MUL_PLTFM_OS_WIN) && !defined(MUL_PLTFM_OS_CYGWIN)
	TEST_TRUE(Platform::os == Os::windows);
#elif defined(MUL_PLTFM_OS_CYGWIN)
	TEST_TRUE(Platform::os == Os::cygwin);
#endif
)

TEST_FN(test_stdlib_enum,
	// Platform::stdlib constexpr should be valid
	TEST_TRUE(Platform::stdlib == Stdlib::libcpp ||
			Platform::stdlib == Stdlib::libstdcpp ||
			Platform::stdlib == Stdlib::msvcStl ||
			Platform::stdlib == Stdlib::unknown);

	// Verify it matches the macro
#if defined(MUL_PLTFM_STDLIB_LIBCPP)
	TEST_TRUE(Platform::stdlib == Stdlib::libcpp);
#elif defined(MUL_PLTFM_STDLIB_LIBSTDCPP)
	TEST_TRUE(Platform::stdlib == Stdlib::libstdcpp);
#elif defined(MUL_PLTFM_STDLIB_MSVC)
	TEST_TRUE(Platform::stdlib == Stdlib::msvcStl);
#else
	TEST_TRUE(Platform::stdlib == Stdlib::unknown);
#endif
)

// ============================================================================
// Constexpr Value Tests
// ============================================================================

TEST_FN(test_constexpr_values,
	// Platform::compilerVersion should match macro
	TEST_EQ(MUL_PLTFM_COMPILER_VERSION, Platform::compilerVersion);

	// Platform::cStd should match macro
	TEST_EQ(MUL_PLTFM_C_STD, Platform::cStd);

	// Platform::archBitLen should match macro and be 32 or 64
	TEST_EQ(MUL_PLTFM_ARCH_BIT_LEN, Platform::archBitLen);
	TEST_TRUE(Platform::archBitLen == 32 || Platform::archBitLen == 64);

	// Platform::archBitLen should match sizeof(void*)
	TEST_EQ((int)(sizeof(void*) * 8), Platform::archBitLen);
)

TEST_FN(test_endianness_constexpr,
	// Platform::isLittleEndian and Platform::isBigEndian should be opposites
	TEST_TRUE(Platform::isLittleEndian != Platform::isBigEndian);

	// Match with macros
#if MUL_PLTFM_ARCH_LITTLE_ENDIAN
	TEST_TRUE(Platform::isLittleEndian);
	TEST_FALSE(Platform::isBigEndian);
#else
	TEST_FALSE(Platform::isLittleEndian);
	TEST_TRUE(Platform::isBigEndian);
#endif
)

TEST_FN(test_os_flags_constexpr,
	// Platform::isUnix should match macro
#if defined(MUL_PLTFM_OS_UNIX)
	TEST_TRUE(Platform::isUnix);
#else
	TEST_FALSE(Platform::isUnix);
#endif

	// Platform::isRtos should match macro
#if defined(MUL_PLTFM_OS_RTOS)
	TEST_TRUE(Platform::isRtos);
#else
	TEST_FALSE(Platform::isRtos);
#endif

	// Platform::isLinuxKernel should match macro
#if defined(MUL_PLTFM_OS_LINUX_KERNEL)
	TEST_TRUE(Platform::isLinuxKernel);
#else
	TEST_FALSE(Platform::isLinuxKernel);
#endif
)

// ============================================================================
// Static Assert Tests (compile-time verification)
// ============================================================================

// These are compile-time tests - if they fail, compilation fails
static_assert(Platform::archBitLen == 32 || Platform::archBitLen == 64,
		"Platform::archBitLen must be 32 or 64");
static_assert(Platform::isLittleEndian || Platform::isBigEndian,
		"Must be either little or big endian");
static_assert(Platform::isLittleEndian != Platform::isBigEndian,
		"Cannot be both little and big endian");
static_assert(Platform::cppStd >= 11, "C++ standard should be at least C++11");

// ============================================================================
// Main
// ============================================================================

KU_MAIN({
	RUN_TEST(test_cpp_standard_macro, eMulUtContinueOnFail);
	RUN_TEST(test_cpp_standard_constexpr, eMulUtContinueOnFail);
	RUN_TEST(test_stdlib_detection, eMulUtContinueOnFail);
	RUN_TEST(test_compiler_enum, eMulUtContinueOnFail);
	RUN_TEST(test_cpuarch_enum, eMulUtContinueOnFail);
	RUN_TEST(test_os_enum, eMulUtContinueOnFail);
	RUN_TEST(test_stdlib_enum, eMulUtContinueOnFail);
	RUN_TEST(test_constexpr_values, eMulUtContinueOnFail);
	RUN_TEST(test_endianness_constexpr, eMulUtContinueOnFail);
	RUN_TEST(test_os_flags_constexpr, eMulUtContinueOnFail);

	TEST_DONE();
})
