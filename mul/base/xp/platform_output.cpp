/*
@file platform_output.cpp

Output operator for Platform struct.
Uses platform macros directly for string output.

*/

#include "mul/base/xp/platform_output.hpp"

namespace mul {

std::ostream& operator<<(std::ostream& os, const Platform&) {
	os << "Platform {\n";
	os << "  compiler:        " << MUL_PLTFM_COMPILER_NAME;
#if defined(MUL_PLTFM_CLANG_VARIANT)
	os << " (" << MUL_PLTFM_CLANG_VARIANT << ")";
#endif
	os << " v" << MUL_PLTFM_COMPILER_VERSION << "\n";
	os << "  cpuArch:         " << MUL_PLTFM_CPU_ARCH
	   << " (" << MUL_PLTFM_ARCH_BIT_LEN << "-bit, "
#if MUL_PLTFM_ARCH_LITTLE_ENDIAN
	   << "little"
#else
	   << "big"
#endif
	   << " endian)\n";
	os << "  os:              " << MUL_PLTFM_OS_NAME;
#if defined(MUL_PLTFM_OS_UNIX)
	os << " [unix]";
#endif
#if defined(MUL_PLTFM_OS_RTOS)
	os << " [rtos]";
#endif
#if defined(MUL_PLTFM_OS_LINUX_KERNEL)
	os << " [kernel]";
#endif
	os << "\n";
	os << "  stdlib:          " << MUL_PLTFM_STDLIB_NAME
	   << " v" << MUL_PLTFM_STDLIB_VERSION << "\n";
	os << "  cStd:            " << MUL_PLTFM_C_STD << "\n";
	os << "  cppStd:          " << MUL_PLTFM_CPP_STD << "\n";
	os << "}";
	return os;
}

}  // namespace mul
