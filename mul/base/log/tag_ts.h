/**
@file tag_ts.h

Time-stamp log-tag generator functions.

@ingroup mulLog
*/

#ifndef MUL_BASE_LOG_TAG_TS_H_
#define MUL_BASE_LOG_TAG_TS_H_

#include "mul/base/log.h"

#ifdef __cplusplus
extern "C" {
#endif

/// Context to be passed to a time-stamp tag-generator function.
typedef struct {
	/// Time-stamp format.
	const char* pTsFormat;
	/// Tag prefix.
	const char* pTagPfx;
} mulTsTagData_t;

/// Time-stamp format in locale-dependent date-time.
extern GLOBAL_VAR const char *g_mulTsFmt_dtime;

/// Time-stamp format in locale-dependent time.
extern GLOBAL_VAR const char *g_mulTsFmt_time;

/// Time-stamp format in "%y%m%d:%H:%M:%S"; e.g.: 170508:21:30:56.
extern GLOBAL_VAR const char *g_mulTsFmt_ymd_hms;

/// Time-stamp format in "%H:%M:%S"; e.g.: 21:30:56.
extern GLOBAL_VAR const char *g_mulTsFmt_hms;

/** Generate a time-stamp in a given format.

@param pBuf buffer to write the time-stamp to
@param nBufSz max # bytes to be written into pBuf (including terminating '\0').
@param psFmt time-stamp format, same format as strftime()
@return # of bytes written into pBuf, not including terminating '\0'.
*/
int mul_ts_mk(char *pBuf, int nBufSz, const char *psFmt);

/** Log-tag generator (type of mulLogTagFn_t) that generates tags with only
a time-stamp in a given format.

@param pCxt: time-stamp format (char*).
@param pBuf: buffer to write the time-stamp to.
@param nBufSz: max # bytes to be written into pBuf (including terminating '\0').

@return # of bytes written into pBuf, not including terminating '\0'.

@see mulLogCxtFn_t
*/
int mul_logtag_ts_sh(void *pCxt, mulLogModule_t *UNUSED_ARG(pLogMod),
		const mulLogAttr_t *UNUSED_ARG(pAttr), char *pTagBuf, int nBufSz);

/** Log-tag generator (type of mulLogCxtFn_t) that generates tags with
time-stamp in a specific format with a prefix string.

The tag will be a concatenation of the following:
tag prefix provided in the given mulTsTagData_t structure (pCxt),
moduleName:logLevel,
character '@',
time-stamp in a format specified in the given mulTsTagData_t structure.

E.g.: LOG:TEST:5@22:47:10, where "LOG:" is the prefix string.

@param pCxt pointer to TS tag generator data (mulTsTagData_t*)
@param pBuf buffer to write the tag to.

@see mulLogCxtFn_t
*/
int mul_logtag_ts_pfx(void *pCxt, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz);

/** Log-tag generator (type of mulLogCxtFn_t) that generates tags with
time stamp for dbg.

E.g.: DBG:TEST:5@22:47:10

@param pCxt pointer to time-stamp format specs (char*)
@param pBuf buffer to write the tag to.

@see mulLogCxtFn_t
*/
int mul_logtag_ts_dbg(void *pCxt, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz);

/** Log-tag generator (type of mulLogCxtFn_t) that generates tags with
time stamp for log.

E.g.: LOG:TEST:5@22:47:10

@param pCxt pointer to time-stamp format specs (char*)
@param pBuf buffer to write the tag to.

@see mulLogCxtFn_t
*/
int mul_logtag_ts_log(void *pCxt, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz);


#ifdef __cplusplus
}
#endif

#endif  // MUL_BASE_LOG_TAG_TS_H_
