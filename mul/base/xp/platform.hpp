/**
@file platform.hpp

C++ platform definitions.

Extends platform.h with C++ standard detection and modern C++ utilities.
Provides type-safe constexpr values and enums wrapping the C macros.

@ingroup mulBase
*/

#ifndef MUL_BASE_XP_PLATFORM_HPP_
#define MUL_BASE_XP_PLATFORM_HPP_

#include "mul/base/xp/platform.h"

// ============================================================================
// C++ Standard Detection
// ============================================================================

// MUL_PLTFM_CPP_STD: Numeric indicator of C++ standard level.
// Values: 11, 14, 17, 20, 23, 26 for corresponding standards.
// Value 3 indicates pre-C++11 (covers C++03 and earlier). Using 3 rather than
// 0 avoids confusion with "unknown" and allows numeric comparisons like
// MUL_PLTFM_CPP_STD >= 11 to work correctly.
#if __cplusplus >= 202602L
	#define MUL_PLTFM_CPP_STD 26
#elif __cplusplus >= 202302L
	#define MUL_PLTFM_CPP_STD 23
#elif __cplusplus >= 202002L
	#define MUL_PLTFM_CPP_STD 20
#elif __cplusplus >= 201703L
	#define MUL_PLTFM_CPP_STD 17
#elif __cplusplus >= 201402L
	#define MUL_PLTFM_CPP_STD 14
#elif __cplusplus >= 201103L
	#define MUL_PLTFM_CPP_STD 11
#else
	#define MUL_PLTFM_CPP_STD 3
#endif

// ============================================================================
// C++ Standard Library Detection
// ============================================================================

// Include a minimal header to trigger stdlib macro definitions.
// <ciso646> is empty in C++ but defines __GLIBCXX__ etc.
// In C++20+ we could use <version>, but that doesn't exist in older standards.
#if __cplusplus >= 202002L
#include <version>
#elif __cplusplus >= 201103L
#include <ciso646>
#endif

#if defined(_LIBCPP_VERSION)
	#define MUL_PLTFM_STDLIB_LIBCPP 1
	#define MUL_PLTFM_STDLIB_NAME "libc++"
	#define MUL_PLTFM_STDLIB_VERSION _LIBCPP_VERSION
#elif defined(__GLIBCXX__)
	#define MUL_PLTFM_STDLIB_LIBSTDCPP 1
	#define MUL_PLTFM_STDLIB_NAME "libstdc++"
	#define MUL_PLTFM_STDLIB_VERSION __GLIBCXX__
#elif defined(_MSC_VER)
	#define MUL_PLTFM_STDLIB_MSVC 1
	#define MUL_PLTFM_STDLIB_NAME "msvc_stl"
	#define MUL_PLTFM_STDLIB_VERSION _MSC_VER
#else
	#define MUL_PLTFM_STDLIB_UNKNOWN 1
	#define MUL_PLTFM_STDLIB_NAME "unknown"
	#define MUL_PLTFM_STDLIB_VERSION 0
#endif

// ============================================================================
// C++17+ includes (must be outside namespace)
// ============================================================================

#if MUL_PLTFM_CPP_STD >= 17
#include <string_view>
#endif

// ============================================================================
// Modern C++ Type-Safe Platform Info (C++11+)
// ============================================================================

namespace mul {

// ----------------------------------------------------------------------------
// Enums for type-safe platform values
// ----------------------------------------------------------------------------

namespace plat {

enum class Compiler { gcc, clang, msvc, unknown };
enum class ClangVariant { upstream, apple, android, emscripten, none };
enum class CpuArch { x86, x86_64, arm, arm64, riscv32, riscv64,
                     mips, mips64, wasm32, wasm64, unknown };
enum class Os { linuxOs, macOs, iOs, windows, cygwin, android, freeBsd, netBsd,
                openBsd, qnx, vxWorks, zephyr, freeRtos, nuttX, emscripten,
                linuxKernel, bareMetal, unknown };
enum class Stdlib { libcpp, libstdcpp, msvcStl, unknown };

}  // namespace plat

// ----------------------------------------------------------------------------
// Platform struct with static constexpr members (C++11 compatible)
// ----------------------------------------------------------------------------

// Static constexpr data members work correctly for value comparisons in all
// C++ versions. In C++11/14, out-of-class definitions are required if these
// members are ODR-used (address taken, passed by reference). C++17+ provides
// implicit inline, making them fully ODR-safe.

struct Platform {
	using Compiler = plat::Compiler;
	using ClangVariant = plat::ClangVariant;
	using CpuArch = plat::CpuArch;
	using Os = plat::Os;
	using Stdlib = plat::Stdlib;

	// Compiler detection
	static constexpr Compiler compiler =
#if MUL_PLTFM_COMPILER_GCC
		Compiler::gcc;
#elif MUL_PLTFM_COMPILER_CLANG
		Compiler::clang;
#elif MUL_PLTFM_COMPILER_MSVC
		Compiler::msvc;
#else
		Compiler::unknown;
#endif

	static constexpr int compilerVersion = MUL_PLTFM_COMPILER_VERSION;

	// Clang variant
	static constexpr ClangVariant clangVariant =
#if defined(MUL_PLTFM_CLANG_VARIANT_APPLE)
		ClangVariant::apple;
#elif defined(MUL_PLTFM_CLANG_VARIANT_ANDROID)
		ClangVariant::android;
#elif defined(MUL_PLTFM_CLANG_VARIANT_EMSCRIPTEN)
		ClangVariant::emscripten;
#elif defined(MUL_PLTFM_CLANG_VARIANT_UPSTREAM)
		ClangVariant::upstream;
#else
		ClangVariant::none;
#endif

	// C/C++ standards
	// Note: cStd is 0 in C++ translation units because __STDC_VERSION__ is
	// typically undefined when compiling as C++. This is correct behavior.
	static constexpr int cStd = MUL_PLTFM_C_STD;
	static constexpr int cppStd = MUL_PLTFM_CPP_STD;

	// CPU architecture
	static constexpr CpuArch cpuArch =
#if defined(MUL_PLTFM_CPU_X86_64)
		CpuArch::x86_64;
#elif defined(MUL_PLTFM_CPU_X86)
		CpuArch::x86;
#elif defined(MUL_PLTFM_CPU_ARM64)
		CpuArch::arm64;
#elif defined(MUL_PLTFM_CPU_ARM)
		CpuArch::arm;
#elif defined(MUL_PLTFM_CPU_RISCV64)
		CpuArch::riscv64;
#elif defined(MUL_PLTFM_CPU_RISCV32)
		CpuArch::riscv32;
#elif defined(MUL_PLTFM_CPU_MIPS64)
		CpuArch::mips64;
#elif defined(MUL_PLTFM_CPU_MIPS)
		CpuArch::mips;
#elif defined(MUL_PLTFM_CPU_WASM64)
		CpuArch::wasm64;
#elif defined(MUL_PLTFM_CPU_WASM32)
		CpuArch::wasm32;
#else
		CpuArch::unknown;
#endif

	static constexpr int archBitLen = MUL_PLTFM_ARCH_BIT_LEN;

	static constexpr bool isLittleEndian =
#if MUL_PLTFM_ARCH_LITTLE_ENDIAN
		true;
#else
		false;
#endif

	static constexpr bool isBigEndian = !isLittleEndian;

	// Operating system
	static constexpr Os os =
#if defined(MUL_PLTFM_OS_LINUX_KERNEL)
		Os::linuxKernel;
#elif defined(MUL_PLTFM_OS_ANDROID)
		Os::android;
#elif defined(MUL_PLTFM_OS_LINUX)
		Os::linuxOs;
#elif defined(MUL_PLTFM_OS_IOS)
		Os::iOs;
#elif defined(MUL_PLTFM_OS_MACOS)
		Os::macOs;
#elif defined(MUL_PLTFM_OS_CYGWIN)
		Os::cygwin;
#elif defined(MUL_PLTFM_OS_WIN)
		Os::windows;
#elif defined(MUL_PLTFM_OS_FREEBSD)
		Os::freeBsd;
#elif defined(MUL_PLTFM_OS_NETBSD)
		Os::netBsd;
#elif defined(MUL_PLTFM_OS_OPENBSD)
		Os::openBsd;
#elif defined(MUL_PLTFM_OS_QNX)
		Os::qnx;
#elif defined(MUL_PLTFM_OS_VXWORKS)
		Os::vxWorks;
#elif defined(MUL_PLTFM_OS_ZEPHYR)
		Os::zephyr;
#elif defined(MUL_PLTFM_OS_FREERTOS)
		Os::freeRtos;
#elif defined(MUL_PLTFM_OS_NUTTX)
		Os::nuttX;
#elif defined(MUL_PLTFM_OS_EMSCRIPTEN)
		Os::emscripten;
#elif defined(MUL_PLTFM_OS_BARE_METAL)
		Os::bareMetal;
#else
		Os::unknown;
#endif

	static constexpr bool isUnix =
#if defined(MUL_PLTFM_OS_UNIX)
		true;
#else
		false;
#endif

	static constexpr bool isRtos =
#if defined(MUL_PLTFM_OS_RTOS)
		true;
#else
		false;
#endif

	static constexpr bool isLinuxKernel =
#if defined(MUL_PLTFM_OS_LINUX_KERNEL)
		true;
#else
		false;
#endif

	// C++ standard library
	static constexpr Stdlib stdlib =
#if defined(MUL_PLTFM_STDLIB_LIBCPP)
		Stdlib::libcpp;
#elif defined(MUL_PLTFM_STDLIB_LIBSTDCPP)
		Stdlib::libstdcpp;
#elif defined(MUL_PLTFM_STDLIB_MSVC)
		Stdlib::msvcStl;
#else
		Stdlib::unknown;
#endif

	static constexpr int stdlibVersion = MUL_PLTFM_STDLIB_VERSION;

#if MUL_PLTFM_CPP_STD >= 17
	// String names (C++17+)
	static constexpr std::string_view compilerName = MUL_PLTFM_COMPILER_NAME;
	static constexpr std::string_view cpuArchName = MUL_PLTFM_CPU_ARCH;
	static constexpr std::string_view osName = MUL_PLTFM_OS_NAME;
	static constexpr std::string_view stdlibName = MUL_PLTFM_STDLIB_NAME;

#if defined(MUL_PLTFM_CLANG_VARIANT)
	static constexpr std::string_view clangVariantName = MUL_PLTFM_CLANG_VARIANT;
#else
	static constexpr std::string_view clangVariantName = "";
#endif
#endif  // C++17

	// Type trait helpers (C++14+)
#if MUL_PLTFM_CPP_STD >= 14
	template<Compiler C>
	static constexpr bool isCompiler_v = (compiler == C);

	template<Os O>
	static constexpr bool isOs_v = (os == O);

	template<CpuArch A>
	static constexpr bool isCpuArch_v = (cpuArch == A);

	template<Stdlib S>
	static constexpr bool isStdlib_v = (stdlib == S);

	// Convenience aliases
	static constexpr bool isGcc_v = (compiler == Compiler::gcc);
	static constexpr bool isClang_v = (compiler == Compiler::clang);
	static constexpr bool isMsvc_v = (compiler == Compiler::msvc);

	static constexpr bool isLinux_v = (os == Os::linuxOs);
	static constexpr bool isMacOs_v = (os == Os::macOs);
	static constexpr bool isWindows_v = (os == Os::windows);
	static constexpr bool isCygwin_v = (os == Os::cygwin);
	static constexpr bool isAndroid_v = (os == Os::android);
	static constexpr bool isIOs_v = (os == Os::iOs);
	static constexpr bool isLinuxKernel_v = (os == Os::linuxKernel);

	static constexpr bool isX86_v = (cpuArch == CpuArch::x86);
	static constexpr bool isX86_64_v = (cpuArch == CpuArch::x86_64);
	static constexpr bool isArm_v = (cpuArch == CpuArch::arm);
	static constexpr bool isArm64_v = (cpuArch == CpuArch::arm64);

	static constexpr bool isLibcpp_v = (stdlib == Stdlib::libcpp);
	static constexpr bool isLibstdcpp_v = (stdlib == Stdlib::libstdcpp);
	static constexpr bool isMsvcStl_v = (stdlib == Stdlib::msvcStl);

	static constexpr bool isLittleEndian_v = isLittleEndian;
	static constexpr bool isBigEndian_v = isBigEndian;
	static constexpr bool is64Bit_v = (archBitLen == 64);
	static constexpr bool is32Bit_v = (archBitLen == 32);
	static constexpr bool isUnix_v = isUnix;
	static constexpr bool isRtos_v = isRtos;
#endif  // C++14
};

// ----------------------------------------------------------------------------
// C++20: Concepts for platform constraints
// ----------------------------------------------------------------------------

#if MUL_PLTFM_CPP_STD >= 20

namespace plat {

// Concepts for constraining templates by platform properties.
template<Compiler C>
concept IsCompiler_c = (Platform::compiler == C);

template<Os O>
concept IsOs_c = (Platform::os == O);

template<CpuArch A>
concept IsCpuArch_c = (Platform::cpuArch == A);

template<Stdlib S>
concept IsStdlib_c = (Platform::stdlib == S);

// Type constraints for endianness and architecture
// These are concepts that take a type parameter (dummy) to satisfy concept syntax
// Use: template<typename T> requires LittleEndian_c<T>
template<typename>
concept LittleEndian_c = Platform::isLittleEndian;

template<typename>
concept BigEndian_c = Platform::isBigEndian;

template<typename>
concept Is64Bit_c = (Platform::archBitLen == 64);

template<typename>
concept Is32Bit_c = (Platform::archBitLen == 32);

template<typename>
concept IsUnix_c = Platform::isUnix;

template<typename>
concept IsRtos_c = Platform::isRtos;

}  // namespace plat

#endif  // C++20

}  // namespace mul

#endif  // MUL_BASE_XP_PLATFORM_HPP_
