/*
@file platform_unit_cpp17.cpp

Unit tests for platform.hpp - C++17 features.
Tests string_view name constants available in C++17+.
*/

#include "mul/base/xp/platform.hpp"
#include "mul/base/ku_main.h"
#include "mul/base/simp_unit.h"

#include <cstring>

// Helper macros not in simp_unit.h
#define TEST_FALSE(expr) TEST_TRUE(!(expr))
#define TEST_GT(a, b) TEST_TRUE((a) > (b))
#define TEST_GE(a, b) TEST_TRUE((a) >= (b))

// Verify we're compiling with C++17
static_assert(__cplusplus >= 201703L, "This test requires C++17 or later");
static_assert(MUL_PLTFM_CPP_STD >= 17, "MUL_PLTFM_CPP_STD should be >= 17");

using mul::Platform;
using namespace mul::plat;

TEST_PREPARE(eMulUtContinueOnFail);

// ============================================================================
// String View Name Tests
// ============================================================================

TEST_FN(test_compiler_name,
	// Platform::compilerName should be non-empty
	TEST_FALSE(Platform::compilerName.empty());

	// Should match the macro
	TEST_EQ(0, Platform::compilerName.compare(MUL_PLTFM_COMPILER_NAME));

	// Should be one of known values
	TEST_TRUE(Platform::compilerName == "gcc" ||
			Platform::compilerName == "clang" ||
			Platform::compilerName == "msvc" ||
			Platform::compilerName == "unknown");
)

TEST_FN(test_cpu_arch_name,
	// Platform::cpuArchName should be non-empty
	TEST_FALSE(Platform::cpuArchName.empty());

	// Should match the macro
	TEST_EQ(0, Platform::cpuArchName.compare(MUL_PLTFM_CPU_ARCH));

	// Should be one of known values
	TEST_TRUE(Platform::cpuArchName == "x86" ||
			Platform::cpuArchName == "x86_64" ||
			Platform::cpuArchName == "arm" ||
			Platform::cpuArchName == "arm64" ||
			Platform::cpuArchName == "riscv32" ||
			Platform::cpuArchName == "riscv64" ||
			Platform::cpuArchName == "mips" ||
			Platform::cpuArchName == "mips64" ||
			Platform::cpuArchName == "wasm32" ||
			Platform::cpuArchName == "wasm64" ||
			Platform::cpuArchName == "unknown");
)

TEST_FN(test_os_name,
	// Platform::osName should be non-empty
	TEST_FALSE(Platform::osName.empty());

	// Should match the macro
	TEST_EQ(0, Platform::osName.compare(MUL_PLTFM_OS_NAME));
)

TEST_FN(test_stdlib_name,
	// Platform::stdlibName should be non-empty
	TEST_FALSE(Platform::stdlibName.empty());

	// Should match the macro
	TEST_EQ(0, Platform::stdlibName.compare(MUL_PLTFM_STDLIB_NAME));

	// Should be one of known values
	TEST_TRUE(Platform::stdlibName == "libc++" ||
			Platform::stdlibName == "libstdc++" ||
			Platform::stdlibName == "msvc_stl" ||
			Platform::stdlibName == "unknown");
)

#if defined(MUL_PLTFM_COMPILER_CLANG)
TEST_FN(test_clang_variant_name,
	// Platform::clangVariantName should be non-empty for clang
	TEST_FALSE(Platform::clangVariantName.empty());

	// Should match the macro
	TEST_EQ(0, Platform::clangVariantName.compare(MUL_PLTFM_CLANG_VARIANT));

	// Should be one of known values
	TEST_TRUE(Platform::clangVariantName == "upstream" ||
			Platform::clangVariantName == "apple" ||
			Platform::clangVariantName == "android" ||
			Platform::clangVariantName == "emscripten");
)
#else
TEST_FN(test_clang_variant_name_empty,
	// Platform::clangVariantName should be empty for non-clang
	TEST_TRUE(Platform::clangVariantName.empty());
)
#endif

// ============================================================================
// String View Constexpr Tests
// ============================================================================

TEST_FN(test_string_views_are_constexpr,
	// Verify string_views can be used at compile-time
	constexpr auto cn = Platform::compilerName;
	constexpr auto an = Platform::cpuArchName;
	constexpr auto on = Platform::osName;
	constexpr auto sn = Platform::stdlibName;

	TEST_FALSE(cn.empty());
	TEST_FALSE(an.empty());
	TEST_FALSE(on.empty());
	TEST_FALSE(sn.empty());
)

// ============================================================================
// Compile-time Static Asserts
// ============================================================================

static_assert(!Platform::compilerName.empty(), "Platform::compilerName should not be empty");
static_assert(!Platform::cpuArchName.empty(), "Platform::cpuArchName should not be empty");
static_assert(!Platform::osName.empty(), "Platform::osName should not be empty");
static_assert(!Platform::stdlibName.empty(), "Platform::stdlibName should not be empty");

// ============================================================================
// Main
// ============================================================================

KU_MAIN({
	RUN_TEST(test_compiler_name, eMulUtContinueOnFail);
	RUN_TEST(test_cpu_arch_name, eMulUtContinueOnFail);
	RUN_TEST(test_os_name, eMulUtContinueOnFail);
	RUN_TEST(test_stdlib_name, eMulUtContinueOnFail);
#if defined(MUL_PLTFM_COMPILER_CLANG)
	RUN_TEST(test_clang_variant_name, eMulUtContinueOnFail);
#else
	RUN_TEST(test_clang_variant_name_empty, eMulUtContinueOnFail);
#endif
	RUN_TEST(test_string_views_are_constexpr, eMulUtContinueOnFail);

	TEST_DONE();
})
