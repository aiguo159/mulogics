/**
@file tag_fn.h

Log-tag generator functions.

@ingroup mulLog
*/

#ifndef MUL_BASE_LOG_TAG_FN_H_
#define MUL_BASE_LOG_TAG_FN_H_

#include "mul/base/log.h"
#include "mul/base/xio.h"

/// Declares a mulLogTagFn_t function.
#define MUL_DECL_LOG_TAG_FN(__fn_name)  \
int __fn_name(mulLogger_t *pLogger, mulLogModule_t *pLogMod,  \
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz);

/// Defines a mulLogTagFn_t function that generates tag via the given statement.
#define MUL_DEFN_LOG_TAG_FN(__fn_name, ...)  \
int __fn_name(mulLogger_t *pLogger, mulLogModule_t *pLogMod,  \
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz) {  \
	__VA_ARGS__;  \
}

/// Declares a mulLogCxtFn_t function.
#define MUL_DECL_LOG_XT_FN(__fn_name)  \
void *__fn_name(struct _mulLogger *pLogger, mulLogModule_t *pLogMod,  \
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz, int *tagLen)

/// Defines a mulLogCxtFn_t function that generates tag via the given statement
/// and returns pLoggerCxt of pLogger.
#define MUL_DEFN_LOG_XT_FN(__fn_name, ...)  \
void *__fn_name(struct _mulLogger *pLogger, mulLogModule_t *pLogMod,  \
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz, int *tagLen) {  \
	*tagLen = __VA_ARGS__; \
	return ((*tagLen) > 0) ? pLogger->pLoggerCxt : NULL;  \
}

#ifdef __cplusplus
extern "C" {
#endif

#define __MUL_DEFN_LOG_TAG_FN_ONE_OP_ST(__fn_name, __print_op)  \
static inline MUL_DEFN_LOG_TAG_FN(__fn_name,  \
int nx = __print_op;  \
return (nx >= nBufSz) ? nBufSz - 1 : nx;)

#define __MUL_LOGTAG_NAME_LVL()  \
snprintf(pTagBuf, nBufSz, "%s:%d", (pLogMod)->psName, pAttr->nLvl_)

/// A tag function that generates tags in the format of "name:lvl".
__MUL_DEFN_LOG_TAG_FN_ONE_OP_ST(mul_logtag_name_lvl,
		__MUL_LOGTAG_NAME_LVL()
)

//

#define __MUL_LOGTAG_LOG_NAME_LVL()  \
snprintf(pTagBuf, nBufSz, "LOG:%s:%d", (pLogMod)->psName, pAttr->nLvl_)

/// A tag function that generates tags in the format of "LOG:name:lvl".
__MUL_DEFN_LOG_TAG_FN_ONE_OP_ST(mul_logtag_log_name_lvl,
		__MUL_LOGTAG_LOG_NAME_LVL()
)

//

#define __MUL_LOGTAG_DBG_NAME_LVL()  \
snprintf(pTagBuf, nBufSz, "DBG:%s:%d", (pLogMod)->psName, pAttr->nLvl_)

/// A tag function that generates tags in the format of "DBG:name:lvl".
__MUL_DEFN_LOG_TAG_FN_ONE_OP_ST(mul_logtag_dbg_name_lvl,
		__MUL_LOGTAG_DBG_NAME_LVL()
)

//

#define __MUL_LOGTAG_FILE_LINE()  \
snprintf(pTagBuf, nBufSz, "%s#%d", pAttr->psFile_, pAttr->nLine_)

/// A tag function that generates tags in the format of
/// "fn_name@file_name#line".
/// This tag has complete info to identify the source of the log.
__MUL_DEFN_LOG_TAG_FN_ONE_OP_ST(mul_logtag_file_line,
		__MUL_LOGTAG_FILE_LINE()
)

//

#define __MUL_LOGTAG_FN_FILE_LINE()  \
snprintf(pTagBuf, nBufSz, "%s@%s#%d", pAttr->psFn_, pAttr->psFile_, pAttr->nLine_)

/// A tag function that generates tags in the format of
/// "fn_name@file_name#line".
__MUL_DEFN_LOG_TAG_FN_ONE_OP_ST(mul_logtag_fn_file_line,
		__MUL_LOGTAG_FN_FILE_LINE()
)

//

#define __MUL_LOGTAG_FULL()  \
snprintf(pTagBuf, nBufSz, "%s:%d:%s@%s#%d", (pLogMod)->psName, pAttr->nLvl_,  \
		pAttr->psFn_, pAttr->psFile_, pAttr->nLine_)

/// A tag function that generates tags in the format of
/// "name:lvl:fn_name@file_name#line".
__MUL_DEFN_LOG_TAG_FN_ONE_OP_ST(mul_logtag_full,
		__MUL_LOGTAG_FULL()
)

//

#define __MUL_LOGTAG_NAME_FILE_LINE()  \
snprintf(pTagBuf, nBufSz, "%s:%d:%s#%d", (pLogMod)->psName, pAttr->nLvl_,  \
		pAttr->psFile_, pAttr->nLine_)

/// A tag function that generates tags in the format of
/// "name:lvl:file_name#line".
__MUL_DEFN_LOG_TAG_FN_ONE_OP_ST(mul_logtag_name_file_line,
		__MUL_LOGTAG_NAME_FILE_LINE()
)

/// A log-context function that generates tags in the format of "name:lvl",
/// and returns pLoggerCxt of the given logger.
MUL_DECL_LOG_XT_FN(mul_log_cxt_name_lvl);

/// A log-context function that generates tags in the format of "LOG:name:lvl",
/// and returns pLoggerCxt of the given logger.
MUL_DECL_LOG_XT_FN(mul_log_cxt_log_name_lvl);

/// A log-context function that generates tags in the format of "DBG:name:lvl",
/// and returns pLoggerCxt of the given logger.
MUL_DECL_LOG_XT_FN(mul_log_cxt_dbg_name_lvl);

/// A log-context function that generates tags in the format of
/// "file_name#line", and returns pLoggerCxt of the given logger.
/// Tag generated has complete info to identify the source of the log.
MUL_DECL_LOG_XT_FN(mul_log_cxt_file_line);

/// A log-context function that generates tags in the format of
/// "fn_name@file_name#line", and returns pLoggerCxt of the given logger.
MUL_DECL_LOG_XT_FN(mul_log_cxt_fn_file_line);

/// A log-context function that generates tags in the format of
/// "name:lvl:fn_name@file_name#line",
/// and returns pLoggerCxt of the given logger.
MUL_DECL_LOG_XT_FN(mul_log_cxt_full);

/// A log-context function that generates tags in the format of
/// "name:lvl:file_name#line",
/// and returns pLoggerCxt of the given logger.
MUL_DECL_LOG_XT_FN(mul_log_cxt_name_file_line);

/// Type of log filter function.
/// @param pCxt: filter-specific data.
/// @param pLogMod: log module.
/// @param nLvl: log severity level of the current log message to filter.
/// @return <= 0 to indicate log should be ignored (filtered), >0 to proceed.
typedef int (mulLogFilterFn_t)(
		void *pCxt, const mulLogModule_t *pLogMod, int nLvl);

/// Data type to be passed to a tag function which checks a log filter first.
typedef struct {
/// Pointer to context data that will be passed to the filter.
	void *pFilterObj;

/// Filter function.
	mulLogFilterFn_t *filter_fn;

/// Pointer to context data for the actual tag generator.
	void *pTagCxt;

} mulLogFilterTag_t;

/// A log-context function that checks a filter first. It only proceeds to
/// generate the tag if filter passes.
void *mul_log_cxt_w_filter(mulLogger_t *pLogger, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz, int *tagLen);

/// Data type to be passed to a tag function which combines the tags
/// from 2 tag-generators.
typedef struct {
/// Separator that goes between the 2 tags.
	const char *psSeparator;

/// Length of the separator.
	unsigned int nSepLen;

/// Pointer to data to be passed to 1st tag function.
	void *pTagCxt_1;

/// 1st tag function.
	mulLogTagFn_t *tag_fn_1;

/// Pointer to data to be passed to 2nd tag function.
	void *pTagCxt_2;

/// 2nd tag function.
	mulLogTagFn_t *tag_fn_2;

} mulLogDualTag_t;

/// A dual-tag function which concatenates tags generated by 2 tag-generators.
/// The tag generated by the 1st tag function has higher severity level.
/// @param pXt: pointer to a type of mulLogFilterTag_t.
int mul_logtag_dual_p1(void *pXt, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz);

/// A dual-tag function which concatenates tags generated by 2 tag-generators.
/// The tag generated by the 2nd tag function has higher severity level.
/// @param pXt: pointer to a type of mulLogFilterTag_t.
int mul_logtag_dual_p2(void *pXt, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz);

#ifdef __cplusplus
}
#endif

#endif  // MUL_BASE_LOG_TAG_FN_H_
