/**
@file logger_printf_sanity.c

Sanity test of logging using printf, also provides examples of how to use the
logging APIs.
*/

#include "mul/base/buf_printf.h"
#include "mul/base/ku_main.h"
#include "mul/base/log.h"
#include "mul/base/log/logger_printf.h"
#include "mul/base/log/tag_fn.h"
#include "mul/base/xio.h"

extern void log_strip_test(void);

KU_MAIN({
	mulLogModule_t *logMod = MUL_LOG_MOD();
	mul_logmod_set_lvl(logMod, eLogLvlLowest, eLogLvlLowest);

	MUL_LOGGER_SETUP_PRINTF(MUL_LOGGER_DEFAULT());
	MUL_LOGGER_DEFAULT()->get_cxt_fn = mul_log_cxt_name_lvl;
	MUL_LOGGER_DEFAULT()->buf_printf_fn =
			(mulBufPrintFn_t*)mul_buf_printf_fx_addr;

	//mul_log_set_err_emitter(NULL, mul_log_part_printf);
	mul_logmod_set_flag(NULL, 1);

	int nx = 101;
	MUL_PRINTF("\n==========\n\n");
	mul_log(logMod, eLogLvlAlways, "just a test: %d", nx++);

	mul_log(logMod, eLogLvlFatal, "just a test: %d", nx++);
	mul_log(logMod, eLogLvlAlert, "just a test: %d", nx++);
	mul_log(logMod, eLogLvlCritical, "just a test: %d", nx++);
	mul_log(logMod, eLogLvlError, "just a test: %d", nx++);
	mul_log(logMod, eLogLvlWarning, "just a test: %d", nx++);
	mul_log(logMod, eLogLvlNotice, "just a test: %d", nx++);
	mul_log(logMod, eLogLvlInfo, "just a test: %d", nx++);
	mul_log(logMod, eLogLvlDbg, "just a test: %d", nx++);
	mul_log(logMod, eLogLvlVerbose, "just a test: %d", nx++);
	mul_log(logMod, eLogLvlXtra1, "just a test: %d", nx++);
	mul_log(logMod, eLogLvlXtra2, "just a test: %d", nx++);
	mul_log(logMod, eLogLvlLowest, "just a test: %d", nx++);

	unsigned int ny = 280;
	MUL_PRINTF("\n==========\n\n");
	mul_log_ALWAYS(logMod, "sure %s %u", "why", ny++);
	mul_log_FATAL(logMod, "sure %s %u", "why", ny++);
	mul_log_ALERT(logMod, "sure %s %u", "why", ny++);
	mul_log_CRITICAL(logMod, "sure %s %u", "why", ny++);
	mul_log_ERROR(logMod, "sure %s %u", "why", ny++);
	mul_log_WARNING(logMod, "sure %s %u", "why", ny++);
	mul_log_NOTICE(logMod, "sure %s %u", "why", ny++);
	mul_log_INFO(logMod, "sure %s %u", "why", ny++);
	mul_log_DBG(logMod, "sure %s %u", "why", ny++);
	mul_log_VERBOSE(logMod, "sure %s %u", "why", ny++);
	mul_log_XTRA_1(logMod, "sure %s %u", "why", ny++);
	mul_log_XTRA_2(logMod, "sure %s %u", "why", ny++);
	mul_log_LOWEST(logMod, "sure %s %u", "why", ny++);

	nx = 101;
	MUL_PRINTF("\n==========\n\n");
	mul_log_0(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_log_1(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_log_2(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_log_3(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_log_4(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_log_5(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_log_6(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_log_7(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_log_8(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_log_9(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_log_10(logMod, "%s aha %s %d", "why", "ok", nx++);
	MUL_PRINTF("\n==========\n\n");

	nx = 880;
	mul_log_(eLogLvlDbg, "%s aha %s %d", "why", "ok", nx++);
	mul_log_(eLogLvlInfo, "%s aha %s %d", "why", "ok", nx++);
	mul_log_INFO_("%s aha %s %d", "why", "ok", nx++);
	mul_log_VERBOSE_("%s aha %s %d", "why", "ok", nx++);
	mul_log_0_("%s aha %s %d", "why", "ok", nx++);
	mul_log_1_("%s aha %s %d", "why", "ok", nx++);
	mul_log_2_("%s aha %s %d", "why", "ok", nx++);
	mul_log_3_("%s aha %s %d", "why", "ok", nx++);
	mul_log_4_("%s aha %s %d", "why", "ok", nx++);
	mul_log_5_("%s aha %s %d", "why", "ok", nx++);
	mul_log_6_("%s aha %s %d", "why", "ok", nx++);
	mul_log_7_("%s aha %s %d", "why", "ok", nx++);
	mul_log_8_("%s aha %s %d", "why", "ok", nx++);
	mul_log_9_("%s aha %s %d", "why", "ok", nx++);
	mul_log_10_("%s aha %s %d", "why", "ok", nx++);
	MUL_PRINTF("\n==========\n\n");

	mul_log_buf(logMod, eLogLvlDbg, logMod->psName, 39, "test buffer");

	nx = 101;
	mul_log_if(nx == 101, MUL_LOG_MOD(), eLogLvlError, "just a test: %d", 101);
	mul_log_if(nx == 92, MUL_LOG_MOD(), eLogLvlError,
			"shouldn't see me: %d", 92);

	int lvl = 5;
	mul_log_v(MUL_LOG_MOD(), lvl, "%s aha %s %d", "why", "ok", 168);
	mul_log_if_v(nx == 101, MUL_LOG_MOD(), lvl, "just a test: %d", 101);
	mul_log_if_v(nx == 92, MUL_LOG_MOD(), lvl,
			"shouldn't see me: %d", 92);

	// Debug log.
	nx = 101;
	DBG_ONLY(MUL_PRINTF("\n==========\n\n"));
	mul_dbg(logMod, eLogLvlAlways, "just a test: %d", nx++);
	mul_dbg(logMod, eLogLvlFatal, "just a test: %d", nx++);
	mul_dbg(logMod, eLogLvlAlert, "just a test: %d", nx++);
	mul_dbg(logMod, eLogLvlCritical, "just a test: %d", nx++);
	mul_dbg(logMod, eLogLvlError, "just a test: %d", nx++);
	mul_dbg(logMod, eLogLvlWarning, "just a test: %d", nx++);
	mul_dbg(logMod, eLogLvlNotice, "just a test: %d", nx++);
	mul_dbg(logMod, eLogLvlInfo, "just a test: %d", nx++);
	mul_dbg(logMod, eLogLvlDbg, "just a test: %d", nx++);
	mul_dbg(logMod, eLogLvlVerbose, "just a test: %d", nx++);
	mul_dbg(logMod, eLogLvlXtra1, "just a test: %d", nx++);
	mul_dbg(logMod, eLogLvlXtra2, "just a test: %d", nx++);
	mul_dbg(logMod, eLogLvlLowest, "just a test: %d", nx++);

	ny = 280;
	DBG_ONLY(MUL_PRINTF("\n==========\n\n"));
	mul_dbg_ALWAYS(logMod, "sure %s %u", "why", ny++);
	mul_dbg_FATAL(logMod, "sure %s %u", "why", ny++);
	mul_dbg_ALERT(logMod, "sure %s %u", "why", ny++);
	mul_dbg_CRITICAL(logMod, "sure %s %u", "why", ny++);
	mul_dbg_ERROR(logMod, "sure %s %u", "why", ny++);
	mul_dbg_WARNING(logMod, "sure %s %u", "why", ny++);
	mul_dbg_NOTICE(logMod, "sure %s %u", "why", ny++);
	mul_dbg_INFO(logMod, "sure %s %u", "why", ny++);
	mul_dbg_DBG(logMod, "sure %s %u", "why", ny++);
	mul_dbg_VERBOSE(logMod, "sure %s %u", "why", ny++);
	mul_dbg_XTRA_1(logMod, "sure %s %u", "why", ny++);
	mul_dbg_XTRA_2(logMod, "sure %s %u", "why", ny++);
	mul_dbg_LOWEST(logMod, "sure %s %u", "why", ny++);

	nx = 101;
	DBG_ONLY(MUL_PRINTF("\n==========\n\n"));
	mul_dbg_0(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_dbg_1(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_dbg_2(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_dbg_3(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_dbg_4(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_dbg_5(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_dbg_6(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_dbg_7(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_dbg_8(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_dbg_9(logMod, "%s aha %s %d", "why", "ok", nx++);
	mul_dbg_10(logMod, "%s aha %s %d", "why", "ok", nx++);
	DBG_ONLY(MUL_PRINTF("\n==========\n\n"));

	nx = 880;
	mul_dbg_(eLogLvlDbg, "%s aha %s %d", "why", "ok", nx++);
	mul_dbg_0_("%s aha %s %d", "why", "ok", nx++);
	mul_dbg_1_("%s aha %s %d", "why", "ok", nx++);
	mul_dbg_2_("%s aha %s %d", "why", "ok", nx++);
	mul_dbg_3_("%s aha %s %d", "why", "ok", nx++);
	mul_dbg_4_("%s aha %s %d", "why", "ok", nx++);
	mul_dbg_5_("%s aha %s %d", "why", "ok", nx++);
	mul_dbg_6_("%s aha %s %d", "why", "ok", nx++);
	mul_dbg_7_("%s aha %s %d", "why", "ok", nx++);
	mul_dbg_8_("%s aha %s %d", "why", "ok", nx++);
	mul_dbg_9_("%s aha %s %d", "why", "ok", nx++);
	mul_dbg_10_("%s aha %s %d", "why", "ok", nx++);
	mul_dbg_INFO_("%s aha %s %d", "why", "ok", nx++);
	DBG_ONLY(MUL_PRINTF("\n==========\n\n"));

	nx = 101;
	mul_dbg_if(nx == 101, MUL_LOG_MOD(), eLogLvlError, "just a test: %d", 101);
	mul_dbg_if(nx == 92, MUL_LOG_MOD(), eLogLvlError,
			"shouldn't see me: %d", 92);

	mul_dbg_v(MUL_LOG_MOD(), lvl, "%s aha %s %d", "why", "ok", 168);
	mul_dbg_if_v(nx == 101, MUL_LOG_MOD(), lvl, "just a test: %d", 101);
	mul_dbg_if_v(nx == 92, MUL_LOG_MOD(), lvl,
			"shouldn't see me: %d", 92);

	log_strip_test();

	return 0;
})
