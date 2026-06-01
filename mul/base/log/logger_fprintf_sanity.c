/*
@file logger_fprintf_sanity.c

*/

#include <stdio.h>

#include "mul/base/buf_printf.h"
#include "mul/base/log.h"
#include "mul/base/log/logger_fprintf.h"

int main(void)
{
	mulLogModule_t *logMod = MUL_LOG_MOD();
	mul_logmod_set_lvl(logMod, eLogLvlLowest, eLogLvlLowest);

	FILE *pf = tmpfile();
	if (!pf) {
		printf("failed to create temp file to write log to\n");
		return -1;
	}

	MUL_LOGGER_SETUP_FPRINTF(MUL_LOGGER_DEFAULT(), pf);
	MUL_LOGGER_DEFAULT()->buf_printf_fn =
			(mulBufPrintFn_t*)mul_buf_printf_fx_addr;

	mul_log(logMod, eLogLvlError, "just a test: %d", 101);
	mul_log_ALERT(logMod, "sure %s %u", "why", 92u);
	mul_log_7(logMod, "%s aha %s %d", "why", "ok", 168);
	mul_log_buf(logMod, eLogLvlDbg, MUL_LOG_MOD()->psName, 39,
			"test buffer");

	int nx = 101;
	mul_log_if(nx == 101, logMod, eLogLvlError, "just a test: %d", 101);

	int lvl = 5;
	mul_log_v(logMod, lvl, "%s aha %s %d", "why", "ok", 168);
	mul_log_if_v(nx == 101, logMod, lvl, "just a test: %d", 101);

	// Debug log.

	mul_dbg(logMod, eLogLvlError, "just a test: %d", 101);
	mul_dbg_ALERT(logMod, "sure %s %u", "why", 92u);
	mul_dbg_7(logMod, "%s aha %s %d", "why", "ok", 168);
	mul_dbg_buf(logMod, eLogLvlDbg, logMod->psName, 39,
			"test buffer");

	mul_dbg_if(nx == 101, logMod, eLogLvlError, "just a test: %d", 101);

	mul_dbg_v(logMod, lvl, "%s aha %s %d", "why", "ok", 168);
	mul_dbg_if_v(nx == 101, logMod, lvl, "just a test: %d", 101);

	rewind(pf);
	char buf[128];
	int n = fread(buf, 1, 127, pf);
	while (n > 0) {
		buf[n] = 0;
		printf("%s", buf);
		n = fread(buf, 1, 127, pf);
	}
	fclose(pf);

	return 0;
}
