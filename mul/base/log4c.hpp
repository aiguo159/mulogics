/**
@file log4c.hpp

@ingroup mulLog

Utility to enable C-Logging-Framework (CLF) to use C++ Logger (log.hpp) as its
logging backend, so mix of C & C++ code can log to the same logger (goes to
the same log file etc.).

Follow these steps to do that:
- Define a CLF logger (mulLogger_t).
- Call l4c_setup() to setup this CLF logger to actually use a C++ Logger.
- For each C-LogModule, create a corresponding C++ LogModule and call
  l4c_connect_logmod to "connect" them together.
- Set the C-LogModule to use the CLF logger created (mul_logmod_set_logger()).
*/

#ifndef MUL_BASE_LOG4C_HPP_
#define MUL_BASE_LOG4C_HPP_

#include "mul/base/log.h"
#include "mul/base/log.hpp"

namespace mul {
namespace log {

/// Setups a C logger to use a C++ logger.
void l4c_setup(mulLogger_t *cl, ::mul::Logger *pl);

/// A CLF log-module needs to have a corresponding C++ LogModule:
/// CLF log module's extension data pointer (pXt) needs to point to the C++
/// LogModule.
inline void l4c_connect_logmod(mulLogModule_t *cm, ::mul::LogModule *pm)
{
	cm->pXt = pm;
}

}  // namespace log
}  // namespace mul

#endif  // MUL_BASE_LOG4C_HPP_
