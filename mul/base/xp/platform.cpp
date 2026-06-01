/*
@file platform.cpp

Out-of-class definitions for static constexpr members (C++11/14 ODR-use).

*/

#include "mul/base/xp/platform.hpp"

namespace mul {

// C++11/14 require out-of-class definitions for ODR-used static constexpr.
// C++17+ makes them implicitly inline.
#if __cplusplus < 201703L

constexpr plat::Compiler Platform::compiler;
constexpr int Platform::compilerVersion;
constexpr plat::ClangVariant Platform::clangVariant;
constexpr int Platform::cStd;
constexpr int Platform::cppStd;
constexpr plat::CpuArch Platform::cpuArch;
constexpr int Platform::archBitLen;
constexpr bool Platform::isLittleEndian;
constexpr bool Platform::isBigEndian;
constexpr plat::Os Platform::os;
constexpr bool Platform::isUnix;
constexpr bool Platform::isRtos;
constexpr bool Platform::isLinuxKernel;
constexpr plat::Stdlib Platform::stdlib;
constexpr int Platform::stdlibVersion;

// C++14 traits
#if __cplusplus >= 201402L
constexpr bool Platform::isGcc_v;
constexpr bool Platform::isClang_v;
constexpr bool Platform::isMsvc_v;
constexpr bool Platform::isLinux_v;
constexpr bool Platform::isMacOs_v;
constexpr bool Platform::isWindows_v;
constexpr bool Platform::isCygwin_v;
constexpr bool Platform::isAndroid_v;
constexpr bool Platform::isIOs_v;
constexpr bool Platform::isLinuxKernel_v;
constexpr bool Platform::isX86_v;
constexpr bool Platform::isX86_64_v;
constexpr bool Platform::isArm_v;
constexpr bool Platform::isArm64_v;
constexpr bool Platform::isLibcpp_v;
constexpr bool Platform::isLibstdcpp_v;
constexpr bool Platform::isMsvcStl_v;
constexpr bool Platform::isLittleEndian_v;
constexpr bool Platform::isBigEndian_v;
constexpr bool Platform::is64Bit_v;
constexpr bool Platform::is32Bit_v;
constexpr bool Platform::isUnix_v;
constexpr bool Platform::isRtos_v;
#endif  // C++14

#endif  // C++11/14

}  // namespace mul
