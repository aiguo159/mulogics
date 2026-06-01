/*
@file ftrace.c

*/

#include "mul/base/log/ftrace.h"

#include <memory.h>

#include "mul/base/xio.h"

GLOBAL_VAR mulLogger_t _g_mulFtraceLoggerDefault = MUL_LOGGER_INIT(NULL,
		NULL, (mulLogTagFn_t*)(void*)mul_ftr_tag_empty, NULL,
		mul_log_write_mssg_null, mul_log_xt_dummy,
		mul_log_write_mssg_null, mul_log_write_part_null, mul_log_xt_dummy,
		mul_log_printf_buf_null, "mul.ftrlog.default");

GLOBAL_VAR mulLogModule_t g_mulFtraceModNull = MUL_LOG_MODU_INIT(
		"NULL", "Null f-trace log module", MUL_DONT_LOG,
		MUL_DONT_LOG, &_g_mulLoggerNull, &_g_mulLoggerNull,
		"mul.ftrace.null");

GLOBAL_VAR mulLogModule_t g_mulFtraceModDefault = MUL_LOG_MODU_INIT(
		"FTR", "Default f-trace log module", MUL_DONT_LOG,
		MUL_DONT_LOG, &_g_mulFtraceLoggerDefault, &_g_mulFtraceLoggerDefault,
		"mul.ftrace.default");

#ifdef MUL_FTRACE
thread_local int _g_mulFtraceCallDepth = 0;
#endif

int mul_ftr_tag_empty(void *UNUSED_ARG(pCxt), char *UNUSED_ARG(pBuf),
		int UNUSED_ARG(nBufSz), const char *UNUSED_ARG(psModName),
		const char *UNUSED_ARG(psFnName), int UNUSED_ARG(nDepth),
		mulFtrAction_t UNUSED_ARG(e))
{
	return 0;
}

int mul_ftr_tag_name_depth(void *UNUSED_ARG(pCxt), char *pBuf, int nBufSz,
		const char *psModName, const char *psFnName, int nDepth,
		mulFtrAction_t e)
{
	int nx;
	switch (e) {
		case eMulFtraceEnter:
			nx = snprintf(pBuf, nBufSz, ">%d:%s:%s", nDepth, psModName, psFnName);
			break;
		case eMulFtraceExit:
			nx = snprintf(pBuf, nBufSz, "<%d:%s:%s", nDepth, psModName, psFnName);
			break;
		case eMulFtraceMssg:
			nx = snprintf(pBuf, nBufSz, "@%d:%s:%s", nDepth, psModName, psFnName);
			break;
		default:// this shall never happen.
			nx = snprintf(pBuf, nBufSz, "?%d:%s:%s", nDepth, psModName, psFnName);
			break;
	}

	return (nx >= nBufSz) ? (nBufSz - 1) : nx;
}

int mul_ftr_tag_ind1(void *pCxt, char *pBuf, int nBufSz, const char *psModName,
		const char *psFnName, int nDepth, mulFtrAction_t e)
{
	mulFtrIndStrInfo_t *psi = (mulFtrIndStrInfo_t*)pCxt;
	if (nDepth < 1) {
		return psi->pFnTag(psi->pNxtCxt, pBuf, nBufSz, psModName,
				psFnName, nDepth, e);
	}
	int nd = nDepth -1;
	int nz;
	int nx = nd * (psi->nLen);
	if (nx > nBufSz) {
		nz = nBufSz % (psi->nLen);
		nx = nz * (psi->nLen);
	} else {
		nz = nd;
	}

	int ny = psi->pFnTag(psi->pNxtCxt, &pBuf[nx], nBufSz - nx, psModName,
			psFnName, nDepth, e);
	if (ny == MUL_DONT_LOG) {
		return MUL_DONT_LOG;
	} else {
		nx = 0;
		for (int i = 0; i < nz; ++i) {
			for (int j = 0; j < psi->nLen; ++j) {
				pBuf[nx++] = psi->psIndStr[j];
			}
		}
	}

	return (ny + nx);
}

int mul_ftr_tag_ind2(void *pCxt, char *pBuf, int nBufSz, const char *psModName,
		const char *psFnName, int nDepth, mulFtrAction_t e)
{
	mulFtrIndStrInfo_t *psi = (mulFtrIndStrInfo_t*)pCxt;
	if (nDepth < 1) {
		return psi->pFnTag(psi->pNxtCxt, pBuf, nBufSz, psModName,
				psFnName, nDepth, e);
	}

	int nd = nDepth - 1;
	int nz;
	int nx = nd * (psi->nLen);
	if (nx > nBufSz) {
		nz = nBufSz % (psi->nLen);
		nx = nz * (psi->nLen);
	} else {
		nz = nd;
	}

	int ny = psi->pFnTag(psi->pNxtCxt, &pBuf[nx], nBufSz - nx, psModName,
			psFnName, nDepth, e);
	if (ny == MUL_DONT_LOG) {
		return MUL_DONT_LOG;
	} else {
		if (ny < nBufSz - nx) {
			nx = 0;
			for (int i = 0; i < nz; ++i) {
				for (int j = 0; j < psi->nLen; ++j) {
					pBuf[nx++] = psi->psIndStr[j];
				}
			}
			return (ny + nx);
		} else {
			ny = psi->pFnTag(psi->pNxtCxt, pBuf, nBufSz, psModName, psFnName,
					nDepth, e);
			if (ny == nBufSz) {
				return nBufSz;
			} else {
				nx = nBufSz - ny;
				memcpy(&pBuf[nx], pBuf, ny);
				pBuf[nBufSz] = 0;
				ny = 0;
				for (int i = 0; i < nx % (psi->nLen); ++i) {
					for (int j = 0; j < psi->nLen; ++j) {
						pBuf[ny++] = psi->psIndStr[j];
					}
				}
				for (int i = 0; i < nx - nx % (psi->nLen); ++i) {
					pBuf[ny++] = psi->psIndStr[i];
				}
				return nBufSz;
			}
		}
	}
}
