/*
@file tag_fn.c

*/

#ifdef __KERNEL__
#include <linux/string.h>
#else
#include <string.h>
#endif

#include "mul/base/log/tag_fn.h"

MUL_DEFN_LOG_XT_FN(mul_log_cxt_name_lvl,
		__MUL_LOGTAG_NAME_LVL()
)

MUL_DEFN_LOG_XT_FN(mul_log_cxt_log_name_lvl,
		__MUL_LOGTAG_LOG_NAME_LVL()
)

MUL_DEFN_LOG_XT_FN(mul_log_cxt_dbg_name_lvl,
		__MUL_LOGTAG_DBG_NAME_LVL()
)

MUL_DEFN_LOG_XT_FN(mul_log_cxt_file_line,
		__MUL_LOGTAG_FILE_LINE())

MUL_DEFN_LOG_XT_FN(mul_log_cxt_fn_file_line,
		__MUL_LOGTAG_FN_FILE_LINE()
)

MUL_DEFN_LOG_XT_FN(mul_log_cxt_full,
		__MUL_LOGTAG_FULL()
)

MUL_DEFN_LOG_XT_FN(mul_log_cxt_name_file_line,
		__MUL_LOGTAG_NAME_FILE_LINE()
)

void *mul_log_cxt_w_filter(mulLogger_t *pLogger, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz, int *tagLen)
{
	mulLogFilterTag_t *pd = (mulLogFilterTag_t*)(pLogger->pTagCxt);
	int n = pd->filter_fn(pd->pFilterObj, pLogMod, pAttr->nLvl_);
	if (n > 0) {
		*tagLen = pLogger->tag_gen_fn(pd->pTagCxt, pLogMod, pAttr, pTagBuf, nBufSz);
		if ((*tagLen) >= 0) { return pLogger->pLoggerCxt; }
	}
	return NULL;
}

int mul_logtag_dual_p1(void *pXt, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz)
{
	mulLogDualTag_t *pd = (mulLogDualTag_t*)(pXt);

	int n1 = pd->tag_fn_1(pd->pTagCxt_1, pLogMod, pAttr, pTagBuf, nBufSz);

	if (n1 < 0) {
		pTagBuf[0] = 0;
		return n1;
	}
	if (n1 >= nBufSz - 1) {
		return nBufSz - 1;
	}

	int n2 = nBufSz - n1;
	if ((n2 - 1) <= (int)(pd->nSepLen)) {
		memcpy(&pTagBuf[n1], pd->psSeparator, n2 - 1);
		pTagBuf[nBufSz - 1] = 0;
		return nBufSz - 1;
	} else {
		int nx = pd->tag_fn_2(pd->pTagCxt_2, pLogMod, pAttr,
				&pTagBuf[n1 + pd->nSepLen], n2 - pd->nSepLen);
		if (nx < 0) {
			pTagBuf[0] = 0;
			return nx;
		}

		memcpy(&pTagBuf[n1], pd->psSeparator, pd->nSepLen);
		return n1 + pd->nSepLen + nx;
	}
	// an easier but maybe slower implementation
	/*mulLogDualTag_t *pd = (mulLogDualTag_t*)pCxt;

	char cBuf1[MUL_LOG_TAG_LEN_MAX], cBuf2[MUL_LOG_TAG_LEN_MAX+1];

	if( pd->tag_fn_1( pd->pTagCxt_1, cBuf1, nBufSz, psFile, psFn, nLine, psMod, nLvl )<0 ){
		return MUL_DONT_LOG;
	}
	if( pd->tag_fn_2( pd->pTagCxt_2, cBuf2, nBufSz, psFile, psFn, nLine, psMod, nLvl )<0 ){
		return MUL_DONT_LOG;
	}
	int n1 = snprintf( pBuf, nBufSz, "%s%s%s", cBuf1, pd->psSeparator, cBuf2 );
	if( n1>=nBufSz ){
		return nBufSz-1;
	}
	return n1;
	*/
}

int mul_logtag_dual_p2(void *pXt, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz)
{
	mulLogDualTag_t *pd = (mulLogDualTag_t*)(pXt);

	// Generate tag2 first (higher priority) at the start of buffer.
	int n2 = pd->tag_fn_2(pd->pTagCxt_2, pLogMod, pAttr, pTagBuf, nBufSz);

	if (n2 < 0) {
		pTagBuf[0] = 0;
		return n2;
	}
	if (n2 >= nBufSz - 1) {
		return nBufSz - 1;
	}

	// Calculate space available for tag1 + separator before tag2.
	int spaceForTag1 = nBufSz - n2 - (int)pd->nSepLen - 1;
	if (spaceForTag1 <= 0) {
		// No room for tag1, just return tag2 as-is.
		return n2;
	}

	// Move tag2 to the end to make room for tag1 + separator at front.
	int tag2Pos = spaceForTag1 + (int)pd->nSepLen;
	memmove(&pTagBuf[tag2Pos], pTagBuf, n2 + 1);  // +1 for null terminator

	// Generate tag1 at the front (may be truncated to spaceForTag1).
	int n1 = pd->tag_fn_1(pd->pTagCxt_1, pLogMod, pAttr, pTagBuf, spaceForTag1 + 1);

	if (n1 < 0) {
		// tag1 failed, move tag2 back to front.
		memmove(pTagBuf, &pTagBuf[tag2Pos], n2 + 1);
		return n2;
	}

	if (n1 > spaceForTag1) {
		n1 = spaceForTag1;
	}

	// Insert separator between tag1 and tag2.
	memcpy(&pTagBuf[n1], pd->psSeparator, pd->nSepLen);

	// If tag1 was shorter than expected, shift tag2 left.
	int actualTag2Pos = n1 + (int)pd->nSepLen;
	if (actualTag2Pos != tag2Pos) {
		memmove(&pTagBuf[actualTag2Pos], &pTagBuf[tag2Pos], n2 + 1);
	}

	return n1 + pd->nSepLen + n2;
}
