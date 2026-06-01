/*
@file log.c

*/

#include "mul/base/log.h"
#include "mul/base/xio.h"

GLOBAL_INV const mulLogger_t _g_mulLoggerNull = MUL_LOGGER_INIT(
		mul_log_cxt_notag, NULL, NULL, NULL, mul_log_write_mssg_null,
		mul_log_xt_dummy, mul_log_write_mssg_null,
		mul_log_write_part_null, mul_log_xt_dummy,
		mul_log_printf_buf_null, "mul.logger.null");

GLOBAL_VAR mulLogger_t _g_mulLoggerDefault = MUL_LOGGER_INIT(
		mul_log_cxt_notag, NULL, NULL, NULL,
		mul_log_write_mssg_null, mul_log_xt_dummy,
		mul_log_write_mssg_null, mul_log_write_part_null, mul_log_xt_dummy,
		mul_log_printf_buf_null, "mul.logger.default");

GLOBAL_INV const mulLogModule_t _g_mulLogModNull = MUL_LOG_MODU_INIT(
		"NULL", "Null log module",
		MUL_DONT_LOG, MUL_DONT_LOG,
		&_g_mulLoggerNull, &_g_mulLoggerNull,
		"mul.logmod.null");

GLOBAL_VAR mulLogModule_t _g_mulLogModDefault = MUL_LOG_MODU_INIT(
		"APP", "default log module for application",
		eLogLvlError, eLogLvlError,
		&_g_mulLoggerDefault, &_g_mulLoggerDefault,
		"mul.logmod.appDefault");

GLOBAL_VAR mulLogModule_t _g_mulLogMod4Mul = MUL_LOG_MODU_INIT(
		"MUL", "default log module for mul",
		eLogLvlError, eLogLvlError,
		&_g_mulLoggerDefault, &_g_mulLoggerDefault,
		"mul.logmod.mulDefault");

//_mul_log_failsafe_write_fn(_mulLogFailSafeWriteCxt, __VA_ARGS__)

int mul_logmod_set_flag(mulLogModule_t *pMod, int nFlag)
{
	if (pMod) {
		pMod->nFlag = nFlag;
		return eMulOK;
	} else {
		_MUL_LOG_FAILSAFE_WRITE_ERR("%s: log module is null\n", __func__);
		return eMulErrArg;
	}
}

int mul_logmod_set_lvl(mulLogModule_t *pMod, int logLvl, int dbgLvl)
{
	if (pMod) {
		pMod->nLogLvl = logLvl;
		pMod->nDbgLvl = dbgLvl;
		return eMulOK;
	} else {
		_MUL_LOG_FAILSAFE_WRITE_ERR("%s: log module is null\n", __func__);
		return eMulErrArg;
	}
}

int mul_logmod_set_logger(mulLogModule_t *pMod, mulLogger_t *pAonLogger,
		mulLogger_t *pDbgLogger)
{
	if (pMod && pAonLogger && pDbgLogger) {
		pMod->pAonLogger = pAonLogger;
		pMod->pDbgLogger = pDbgLogger;
		return eMulOK;
	} else {
		return eMulErrArg;
	}
}

int mul_logmod_update(mulLogModule_t *pMod, const char *psName,
		const char *psDesp)
{
	if (pMod && psName && psDesp) {
		pMod->psName = psName;
		pMod->psDesp = psDesp;
		return eMulOK;
	} else {
		_MUL_LOG_FAILSAFE_WRITE_ERR("%s: null argument(s): %p, %p, %p\n",
				__func__, pMod, psName, psDesp);
		return eMulErrArg;
	}
}

int mul_logmod_print(const mulLogModule_t *pMod, void *pCxt,
		mulLogPrintfFn_t *pf)
{
	if (pMod && pf) {
		pf(pCxt, "log module name: %s\n  description: %s\n", pMod->psName,
				pMod->psDesp);
		pf(pCxt, "logger: %p (%p)\n", pMod->pAonLogger,
				pMod->pAonLogger->psLoggerId);
		pf(pCxt, "dbg-logger: %p (%s)\n", pMod->pDbgLogger,
				pMod->pDbgLogger->psLoggerId);
		return eMulOK;
	} else {
		_MUL_LOG_FAILSAFE_WRITE_ERR("%s: either log module or print-function "
				"is null: %p, %p\n", __func__, pMod, pf);
		return eMulErrArg;
	}
}

int mul_logger_set_tag_fn(mulLogger_t *pLogger, void *pXt, mulLogTagFn_t *t_fn)
{
	if (pLogger && t_fn) {
		pLogger->pTagCxt = pXt;
		pLogger->tag_gen_fn = t_fn;
		return eMulOK;
	} else {
		_MUL_LOG_FAILSAFE_WRITE_ERR("%s: either logger or tag-function "
				"is null: %p, %p\n", __func__, pLogger, t_fn);
		return eMulErrArg;
	}
}

int mul_logger_set_cxt_fn(mulLogger_t *pLogger, mulLogCtxFn_t *t_fn)
{
	if (pLogger && t_fn) {
		pLogger->get_cxt_fn = t_fn;
		return eMulOK;
	} else {
		_MUL_LOG_FAILSAFE_WRITE_ERR("%s: either logger or get-context-function "
				"is null: %p, %p\n", __func__, pLogger, t_fn);
		return eMulErrArg;
	}
}

int mul_logtag_null(void *UNUSED_ARG(pCxt), mulLogModule_t *UNUSED_ARG(pMod),
		const mulLogAttr_t *UNUSED_ARG(pAttr),
		char *UNUSED_ARG(pTagBuf), int UNUSED_ARG(nBufSz))
{
	return 0;
}

void *mul_log_cxt_notag(mulLogger_t *pLogger, mulLogModule_t *UNUSED_ARG(pMod),
		const mulLogAttr_t *UNUSED_ARG(pAttr),
		char *UNUSED_ARG(pTagBuf), int UNUSED_ARG(nBufSz), int *tagLen)
{
	*tagLen = 0;
	return pLogger->pLoggerCxt;
}

void *mul_log_cxt_gentag(mulLogger_t *pLogger, mulLogModule_t *pMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz, int *tagLen)
{
	*tagLen = pLogger->tag_gen_fn(
			pLogger->pTagCxt, pMod, pAttr, pTagBuf, nBufSz);
	if (*tagLen >= 0) {
		return pLogger->pLoggerCxt;
	} else {
		return NULL;
	}
}

void mul_log_write_mssg_null(void *UNUSED_ARG(p),
		const mulLogAttr_t *UNUSED_ARG(pAttr),
		const char *UNUSED_ARG(psTag), const char *UNUSED_ARG(format), ...)
{}

void mul_log_write_part_null(void *pCtxt, const char *format, ...)
{}

void mul_log_printf_buf_null(void *UNUSED_ARG(pCxt),
		mulLogPrintfFn_t *UNUSED_ARG(pf), const void *UNUSED_ARG(pBuf),
		unsigned int UNUSED_ARG(uLen))
{}

void mul_log_xt_dummy(void *UNUSED_ARG(p))
{}
