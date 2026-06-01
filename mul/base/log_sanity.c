/*
@file log_sanity.c

*/

#include "mul/base/ku_main.h"

#define MUL_LOG_STRIP_LVL eLogLvlDbg
#include "mul/base/log.h"

KU_MAIN({
	mul_log_set_failsafe_writer(NULL, NULL);
	mul_log_set_failsafe_writer(NULL, mul_log_write_buf_stderr);
	mul_log_set_failsafe_writer(NULL, NULL);

	mul_log(MUL_LOG_MOD(), eLogLvlError, "just a test: %d", 101);
	mul_log_ALERT(MUL_LOG_MOD(), "sure %s %u", "why", 92u);
	mul_log_5(MUL_LOG_MOD(), "%s aha %s %d", "why", "ok", 168);
	mul_log_buf(MUL_LOG_MOD(), eLogLvlDbg, MUL_LOG_MOD()->psName, 39,
			"test buffer");

	int lvl = 5;
	mul_log_buf_v(MUL_LOG_MOD(), lvl, MUL_LOG_MOD()->psName, 39,
			"test buffer");

	int nx = 101;
	mul_log_if(nx == 101, MUL_LOG_MOD(), eLogLvlError, "just a test: %d", 101);

	mul_log_v(MUL_LOG_MOD(), lvl, "%s aha %s %d", "why", "ok", 168);
	mul_log_if_v(nx == 101, MUL_LOG_MOD(), lvl, "just a test: %d", 101);

	mul_log(MUL_LOG_MOD(), 6, "message at log level 6" );
	mul_log(MUL_LOG_MOD(), eLogLvlInfo, "message at log level INFO" );
	mul_log(MUL_LOG_MOD(), eLogLvlError, "message at log level ERROR" );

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

	mul_dbg_if(nx == 101, MUL_LOG_MOD(), eLogLvlError, "just a test: %d", 101);

	mul_dbg_v(MUL_LOG_MOD(), lvl, "%s aha %s %d", "why", "ok", 168);
	mul_dbg_if_v(nx == 101, MUL_LOG_MOD(), lvl, "just a test: %d", 101);

	return 0;
})
