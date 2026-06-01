/*
@file log_strip_sanity.c

*/

#define MUL_LOG_STRIP_LVL 7 //eLogLvlDbg
#define MUL_DBG_STRIP_LVL 8  //eLogLvlVerbose

#include "mul/base/log.h"
#include "mul/base/xio.h"

void log_strip_test(void)
{
	mul_log(MUL_LOG_MOD(), 6, "message at log level 6" );
	mul_log_v(MUL_LOG_MOD(), eLogLvlLowest + 1, "you shouldn't see me" );

	mul_log_4(MUL_LOG_MOD(), "message at log level 4" );

	mul_log(MUL_LOG_MOD(), 9, "something wrong if you see me: stripped" );
	mul_log_10(MUL_LOG_MOD(), "something wrong if you see me: stripped" );
	mul_log_VERBOSE(MUL_LOG_MOD(), "something wrong if you see me: stripped" );

	// Debug log.

	mul_dbg(MUL_LOG_MOD(), 6, "see me only in debug mode" );
	mul_dbg(MUL_LOG_MOD(), eLogLvlError, "just a test: %d", 101);
	mul_dbg_ALERT(MUL_LOG_MOD(), "sure %s %u", "why", 92u);
	mul_dbg_7(MUL_LOG_MOD(), "%s aha %s %d", "why", "ok", 168);
	mul_dbg_buf(MUL_LOG_MOD(), eLogLvlDbg, MUL_LOG_MOD()->psName, 39,
			"test buffer");

	DBG_ONLY(
		int nx = 101;
	)
	mul_dbg_9(MUL_LOG_MOD(),
			"shouldn't see me: stripped %d", eLogLvlVerbose);
	mul_dbg_if(nx == 101, MUL_LOG_MOD(), eLogLvlXtra1, "stripped: %d", 101);
}
