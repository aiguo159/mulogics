// Compare performance of tag function using static pre-defined table of strings
// for depth indentation vs. generating the indentation.

#include "mul/base/log/ftrace.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

typedef struct {
	int nLen;
	const char *psIndStr;
} mulIndStr_t;

/// Definition of data structure to be passed to mul_ftrace_tag_ind_depth().
typedef struct {
	/// Pointer to an array of indent text for each depth.
	const mulIndStr_t *pIndStr;

	/// Max call depth the indent text array can support.
	/// For depth excedding this, the max will be used.
	int nMaxDepth;

	/// Data pointer to be passed to 2ndary tag function.
	void *pNxtCxt;

	/// 2ndary tag function function.
	mulFtrTagFn_t *pFnTag;
}mulFtraceIndInfo_t;

#define MUL_FTRACE_TAG_IND_1SP_DMAX 32
#define MUL_FTRACE_TAG_IND_2SP_DMAX 32

static GLOBAL_VAR const
mulIndStr_t g_mulTagInd1SpBuf[MUL_FTRACE_TAG_IND_1SP_DMAX] = {
	{ 0, "" },
	{ 1, " " },
	{ 2, "  " },
	{ 3, "   " },
	{ 4, "    " },
	{ 5, "     " },
	{ 6, "      " },
	{ 7, "       " },
	{ 8, "        " },
	{ 9, "         " },
	{ 10, "          " },
	{ 11, "           " },
	{ 12, "            " },
	{ 13, "             " },
	{ 14, "              " },
	{ 15, "               " },
	{ 16, "                " },
	{ 17, "                 " },
	{ 18, "                  " },
	{ 19, "                   " },
	{ 20, "                    " },
	{ 21, "                     " },
	{ 22, "                      " },
	{ 23, "                       " },
	{ 24, "                        " },
	{ 25, "                         " },
	{ 26, "                          " },
	{ 27, "                           " },
	{ 28, "                            " },
	{ 29, "                             " },
	{ 30, "                              " },
	{ 31, "                               " }
};

static GLOBAL_VAR mulFtraceIndInfo_t g_mulFtraceInd1spNDInfo = {
	g_mulTagInd1SpBuf,
	MUL_FTRACE_TAG_IND_1SP_DMAX,
	0,
	mul_ftr_tag_name_depth
};

static GLOBAL_VAR const
mulIndStr_t g_mulTagInd2SpBuf[MUL_FTRACE_TAG_IND_2SP_DMAX] = {
	{ 0, "" },
	{ 2, "  " },
	{ 4, "    " },
	{ 6, "      " },
	{ 8, "        " },
	{ 10, "          " },
	{ 12, "            " },
	{ 14, "              " },
	{ 16, "                " },
	{ 18, "                  " },
	{ 20, "                    " },
	{ 22, "                      " },
	{ 24, "                        " },
	{ 26, "                          " },
	{ 28, "                            " },
	{ 30, "                              " },
	{ 32, "                                " },
	{ 34, "                                  " },
	{ 36, "                                    " },
	{ 38, "                                      " },
	{ 40, "                                        " },
	{ 42, "                                          " },
	{ 44, "                                            " },
	{ 46, "                                              " },
	{ 48, "                                                " },
	{ 50, "                                                  " },
	{ 52, "                                                    " },
	{ 54, "                                                      " },
	{ 56, "                                                        " },
	{ 58, "                                                          " },
	{ 60, "                                                            " },
	{ 62, "                                                              " }
};

static GLOBAL_VAR mulFtraceIndInfo_t g_mulFtraceInd2spNDInfo = {
	g_mulTagInd2SpBuf,
	MUL_FTRACE_TAG_IND_2SP_DMAX,
	0,
	mul_ftr_tag_name_depth
};

static uint64_t GetTimeInUs()
{
	struct timeval tv;
	gettimeofday(&tv,NULL);
	return tv.tv_sec*(uint64_t)1000000+tv.tv_usec;
}

int mul_ftrace_tag_ind_depth(void *pCxt, char *pBuf, int nBufSz,
		const char *psName, const char *fnName, int nDepth, mulFtrAction_t e)
{
	mulFtraceIndInfo_t *fti = (mulFtraceIndInfo_t*)pCxt;
	const mulIndStr_t *pis = (nDepth >= fti->nMaxDepth) ?
			&fti->pIndStr[fti->nMaxDepth - 1] : &fti->pIndStr[nDepth];
	const char *psi = pis->psIndStr;
	int n0 = (pis->nLen >= nBufSz) ? nBufSz - 1 : pis->nLen;

	if (fti->pFnTag) {
		int nx = fti->pFnTag(
				fti->pNxtCxt, pBuf, nBufSz, psName, fnName, nDepth, e);
		if (nx > 0) {
			if (nx + n0 > nBufSz) {
				memcpy(&pBuf[nBufSz - nx], pBuf, nx);
				memcpy(pBuf, psi, n0);
				pBuf[nBufSz] = 0;
				return nBufSz;
			} else {
				memcpy(&pBuf[n0], pBuf, nx);
				memcpy(pBuf, psi, n0);
				pBuf[n0 + nx] = 0;
				return n0 + nx;
			}
		} else {
			memcpy(pBuf, psi, n0);
			pBuf[n0] = 0;
			return n0;
		}
	} else {
		memcpy(pBuf, psi, n0);
		pBuf[n0] = 0;
		return n0;
	}
}

int main(int argc, const char *argv[])
{
	int nc = 0;
	int nx = 0;
	int depth = 3;

	if (argc > 1) {
		sscanf(argv[1], "%d", &nc);
	}
	if (nc < 0 || nc > 4) {
		nc = 0;
	}

	if (argc > 2) {
		sscanf(argv[2], "%d", &nx);
	}
	if (nx <= 0) {
		nx = 1000000;
	}
	if (argc > 3) {
		sscanf(argv[3], "%d", &depth);
		if (depth < 0) {
			depth = 3;
		} else if (depth > 31) {
			depth = 31;
		}
	}

	printf("run: test-case: %d, #-loops: %d, depth: %d\n", nc, nx, depth);

	int i;
	char cBuf[256];

	uint64_t t0 = GetTimeInUs();

	switch (nc) {
		case 0:
			for (i = 0; i < nx; ++i) {
				mul_ftrace_tag_ind_depth(&g_mulFtraceInd1spNDInfo, cBuf, 256,
						"TEST", __func__, depth, eMulFtraceEnter);
			}

			printf("time 0: %d us\n", (int)(GetTimeInUs() - t0));

			break;

		case 1:
			for (i = 0; i < nx; ++i) {
				mul_ftrace_tag_ind_depth(&g_mulFtraceInd2spNDInfo, cBuf, 256,
						"TEST", __func__, depth, eMulFtraceEnter);
			}

			printf("time 1: %d us\n", (int)(GetTimeInUs() - t0));
			break;

		case 2: {
			mulFtrIndStrInfo_t ftS1 = { 1, " ", 0, mul_ftr_tag_name_depth };
			for (i = 0; i < nx; ++i) {
				mul_ftr_tag_ind1(&ftS1, cBuf, 256, "TEST", __func__, depth,
						eMulFtraceEnter);
			}

			printf("time 2: %d us\n", (int)(GetTimeInUs() - t0));
		}

			break;

		case 3: {
			mulFtrIndStrInfo_t ftS2 = { 2, "  ", 0, mul_ftr_tag_name_depth };

			for (i = 0; i < nx; ++i) {
				mul_ftr_tag_ind2(&ftS2, cBuf, 256, "TEST", __func__, depth,
						eMulFtraceEnter);
			}

			printf("time 3: %d us\n", (int)(GetTimeInUs() - t0));
		}
			break;

		case 4: {
			mulFtrIndStrInfo_t ftS1 = { 1, " ", 0, mul_ftr_tag_name_depth };
			for (i = 0; i < nx; ++i) {
				mul_ftr_tag_ind2(&ftS1, cBuf, 256, "TEST", __func__, depth,
						eMulFtraceEnter);
			}

			printf("time 4: %d us\n", (int)(GetTimeInUs() - t0));
		}

			break;

	}

	return 0;
}
