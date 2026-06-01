/*
@file buf_printf.c
*/

#include "mul/base/buf_printf.h"
#include "mul/base/printf_fn.h"
#include "mul/base/xio.h"

static const char _mulNullString[] = "(nil)";

// # of bytes required to hold one-line of output excluding prefix,
// including up to 2-bytes of EOL ("\r\n") and terminating '\0'.
#define LINE_SZ_NEEDED 69

void mul_buf_printf(void *pCtxt, mulExtPrintfFn_t *pf,
		mulBufPrintfPrefixFn_t *fx_fn,
		const void *pBuf, unsigned uLen)
{
	if (pBuf) {
		char tmpBuf[LINE_SZ_NEEDED + MUL_BUF_PRINT_PFX_MAX + 1];
		unsigned j = 0;
		unsigned char *px = (unsigned char*)pBuf;
		unsigned char c;

		while (j < uLen) {
			size_t sz = sizeof(tmpBuf);
			char *pTmp = tmpBuf;

			int cnt = fx_fn(pTmp, sz, pBuf, j);
			if (cnt < 0) { return; }
			if (cnt > (int)(sz - LINE_SZ_NEEDED)) {
				pf(pCtxt, "%s", tmpBuf);
			} else {
				pTmp += cnt;
				sz -= cnt;
			}
			unsigned k = 0;
			for (; k < 16 && j < uLen; ++k) {
				MUL_SNPRINTF_N(pTmp, sz, "%02x ", px[j++]);
			}
			unsigned m = k;
			for (; m < 16; ++m) {
				MUL_SNPRINTF_N(pTmp, sz, "   ");
			}
			MUL_SNPRINTF_N(pTmp, sz, "[");
			for (m = j - k; m < j; ++m) {
				c = px[m];
				if (c >= 32 && c < 127) {
					MUL_SNPRINTF_N(pTmp, sz, "%c", c);
				} else {
					MUL_SNPRINTF_N(pTmp, sz, ".");
				}
			}
			pf(pCtxt, "%s]\n", tmpBuf);
		}
	} else {
		pf(pCtxt, "%s\n", _mulNullString);
	}
}

int mul_printf_fx_empty(char *UNUSED_ARG(outBuf), unsigned UNUSED_ARG(len),
		const void *UNUSED_ARG(pBuf), int UNUSED_ARG(offset))
{
	return 0;
}

int mul_printf_fx_offset(char *outBuf, unsigned len,
		const void *pBuf, int offset)
{
	return snprintf(outBuf, len, "0x%03x: ", offset);
}

int mul_printf_fx_addr(char *outBuf, unsigned len,
		const void *pBuf, int offset)
{
	return snprintf(outBuf, len, "%p: ", (const char *)pBuf + offset);
}

void mul_buf_printf_fx_offset(void *pCtxt, mulExtPrintfFn_t *pf,
	const void *pBuf, unsigned uLen)
{
	mul_buf_printf(pCtxt, pf, mul_printf_fx_offset, pBuf, uLen);
}

void mul_buf_printf_fx_addr(void *pCtxt, mulExtPrintfFn_t *pf,
	const void *pBuf, unsigned uLen)
{
	mul_buf_printf(pCtxt, pf, mul_printf_fx_addr, pBuf, uLen);
}

int mul_printf_fx_addr_offset(char *outBuf, unsigned len,
		const void *pBuf, int offset)
{
	return snprintf(outBuf, len, "0x%03x > %p: ", offset,
			(const char *)pBuf + offset);
}

void mul_buf_printf_nlb(void *pCtxt, mulExtPrintfFn_t *pf,
		mulBufPrintfPrefixFn_t *fx_fn,
		const void *pBuf, unsigned uLen)
{
	if (pBuf) {
		char tmpBuf[MUL_BUF_PRINT_PFX_MAX + 1];
		size_t sz = sizeof(tmpBuf);
		unsigned j = 0;
		unsigned char *px = (unsigned char*)pBuf;
		unsigned char c;

		while (j < uLen) {
			int cnt = fx_fn(tmpBuf, sz, pBuf, j);
			if (cnt < 0) { return; }
			pf(pCtxt, "%s", tmpBuf);
			unsigned k = 0;
			for (k = 0; k < 16 && j < uLen; ++k) {
				pf(pCtxt, "%02x ", px[j++]);
			}
			unsigned m = k;
			for (; m < 16; ++m) {
				pf(pCtxt, "   ");
			}
			pf(pCtxt, "[");
			for (m = j - k; m < j; ++m) {
				c = px[m];
				if (c >= 32 && c < 127) {
					pf(pCtxt, "%c", c);
				} else {
					pf(pCtxt, ".");
				}
			}
			pf(pCtxt, "]\n");
		}
	} else {
		pf(pCtxt, "%s\n", _mulNullString);
	}
}
