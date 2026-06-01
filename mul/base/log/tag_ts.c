/*
@file tag_ts.c

*/

// Define _POSIX_C_SOURCE to get localtime_r declaration from <time.h>
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <time.h>

#include "mul/base/log/tag_ts.h"
#include "mul/base/xio.h"

// locale dependent
GLOBAL_VAR const char *g_mulTsFmt_dtime = "%x:%X";
// locale dependent
GLOBAL_VAR const char *g_mulTsFmt_time = "%X";

GLOBAL_VAR const char *g_mulTsFmt_ymd_hms = "%y%m%d:%H:%M:%S";
GLOBAL_VAR const char *g_mulTsFmt_hms = "%H:%M:%S";

int mul_ts_mk(char *pTagBuf, int nBufSz, const char *psFmt)
{
	struct tm tx;
	time_t ts = time(NULL);
	localtime_r(&ts, &tx);
	return (int)strftime(pTagBuf, (size_t)nBufSz, psFmt, &tx);
}

int mul_logtag_ts_sh(void *pCxt, mulLogModule_t *UNUSED_ARG(pLogMod),
		const mulLogAttr_t *UNUSED_ARG(pAttr), char *pTagBuf, int nBufSz)
{
	return mul_ts_mk(pTagBuf, nBufSz, (const char*)pCxt);
}

int mul_logtag_ts_pfx(void *pCxt, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz)
{
	mulTsTagData_t *pTsd = (mulTsTagData_t*)pCxt;

	int nt = snprintf(pTagBuf, nBufSz, "%s%s:%d@",
			pTsd->pTagPfx, pLogMod->psName, pAttr->nLvl_);

	if (nt < 0) { // this shouldn't happen
		return 0;
	}
	if (nt >= nBufSz) { // the whole buffer has been used, no more space left.
		return nBufSz - 1;
	}

	struct tm tx;
	time_t ts = time(NULL);
	localtime_r(&ts, &tx);
	int nx = strftime(&pTagBuf[nt], nBufSz - nt, pTsd->pTsFormat, &tx);

	return nt + nx;
}

static inline int _mul_mk_ts_pfx_safe(const char *pPfxFmt, const char *pTsFmt,
		const char *psMod, int nLvl, char *pTagBuf, int nBufSz)
{
	int nt = snprintf(pTagBuf, nBufSz, pPfxFmt, psMod, nLvl);
	if (nt < 0) { // this shouldn't happen
		return 0;
	}
	if (nt >= nBufSz) {// the whole buffer has been used, no more space left.
		return nBufSz - 1;
	}

	struct tm tx;
	time_t ts = time(NULL);
	localtime_r(&ts, &tx);
	int nx = strftime(&pTagBuf[nt], nBufSz - nt, pTsFmt, &tx);

	return nt + nx;
}

int mul_logtag_ts_dbg(void *pCxt, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz)
{
	return _mul_mk_ts_pfx_safe("DBG:%s:%d@", (const char*)pCxt,
			pLogMod->psName, pAttr->nLvl_, pTagBuf, nBufSz);
}

int mul_logtag_ts_log(void *pCxt, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz)
{
	return _mul_mk_ts_pfx_safe("LOG:%s:%d@", (const char*)pCxt,
			pLogMod->psName, pAttr->nLvl_, pTagBuf, nBufSz);
}
