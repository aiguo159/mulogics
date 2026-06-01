#include "mul/base/_int/log.h"

GLOBAL_VAR mulLogModule_t _g_mulLogMod4Mul = MUL_LOG_MODU_INIT(
		"MUL", "mul default log module",
		eLogLvlError, eLogLvlError,
		&_g_mulLoggerDefault, &_g_mulLoggerDefault,
		"mul.logmod.mulDefault");
