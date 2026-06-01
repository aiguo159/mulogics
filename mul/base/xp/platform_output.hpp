/**
@file platform_output.hpp

Output operator for Platform struct.

@ingroup mulBase
*/

#ifndef MUL_BASE_XP_PLATFORM_OUTPUT_HPP_
#define MUL_BASE_XP_PLATFORM_OUTPUT_HPP_

#include "mul/base/xp/platform.hpp"

#include <ostream>

namespace mul {

std::ostream& operator<<(std::ostream& os, const Platform& p);

}  // namespace mul

#endif  // MUL_BASE_XP_PLATFORM_OUTPUT_HPP_
