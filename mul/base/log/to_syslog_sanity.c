/*
@file to_syslog_sanity.c

*/

#include <stddef.h>

#include "mul/base/buf_printf.h"
#include "mul/base/log.h"

#include "mul/base/log/to_syslog.h"
#include "mul/base/log/tag_fn.h"

int main()
{
	MUL_LOGGER_SETUP_TO_SYSLOG(MUL_LOGGER_DEFAULT());
	MUL_LOGGER_DEFAULT()->get_cxt_fn = mul_log_cxt_name_lvl;
	MUL_LOGGER_DEFAULT()->buf_printf_fn =
			(mulBufPrintFn_t*)mul_buf_printf_fx_addr;

	mulLogModule_t *logMod = MUL_LOG_MOD();
	mul_logmod_set_lvl(logMod, eLogLvlDbg, eLogLvlXtra1);

	mul_log_to_syslog_init("TEST", LOG_NDELAY | LOG_PID | LOG_PERROR | LOG_CONS);
		//MUL_SYSLOG_OPT_DEFAULT);

	int nx = 101;
	mul_log(logMod, eLogLvlError, "an error: %d", nx++);
	mul_log(logMod, eLogLvlWarning, "a warning: %d", nx++);
	mul_log(logMod, eLogLvlNotice, "a notice: %d", nx++);
	mul_log(logMod, eLogLvlVerbose, "shouldn't be there: %d", nx++);
	mul_dbg(logMod, eLogLvlWarning, "dbg warning: %d", nx++);
	mul_dbg(logMod, eLogLvlVerbose, "debug verbose: %d", nx++);
	mul_dbg(logMod, eLogLvlXtra1, "debug xtra1: %d", nx++);
	mul_dbg(logMod, eLogLvlXtra2, "shouldn't be there: %d", nx++);

	return 0;
}
