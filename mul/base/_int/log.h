/**
@file log.h

@ingroup mulBase

*/

#ifndef MUL_BASE__INT_LOG_H_
#define MUL_BASE__INT_LOG_H_

#include "mul/base/log.h"

#ifdef __cplusplus
extern "C" {
#endif

// The default log module for mul internal use.
extern GLOBAL_VAR mulLogModule_t _g_mulLogMod4Mul;

/// Returns the default log module for mul internal use.
static inline mulLogModule_t *_MUL_LOG_MOD(void)
{ return &_g_mulLogMod4Mul; }

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // MUL_BASE__INT_LOG_H_
