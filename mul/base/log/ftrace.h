/**
@file ftrace.h

Function call tracing facility.

Support of "thread local" storage is required for this to work.

@ingroup mulLog
*/

#ifndef MUL_BASE_LOG_FTRACE_H_
#define MUL_BASE_LOG_FTRACE_H_

#include <threads.h>

#include "mul/base/log.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef MUL_FTRACE_TAG_LEN_MAX
/// Maximum # of char-bytes an f-trace tag may have,
/// excluding terminating '\0'.
#define MUL_FTRACE_TAG_LEN_MAX 255
#else
	#if MUL_FTRACE_TAG_LEN_MAX < 63
		#warning "MUL_FTRACE_TAG_LEN_MAX defined may be too short (<63)"
	#endif
#endif

/** F-trace log module.

F-trace uses the same log module and logger as defined in log.h, except:
(1) log level is interpreted as the max function call depth to log -- i.e.,
function call deeper than that will not be logged.
(2) tag function of logger is a different type -- i.e.,
shall be mulFtrTagFn_t instead of mulLogCxtFn_t.
*/
typedef mulLogModule_t mulFtrModule_t;

/// Definitions of function-trace actions.
typedef enum {
	eMulFtraceEnter,
	eMulFtraceExit,
	eMulFtraceMssg
} mulFtrAction_t;

/// Trace-tag generator function type.
/// A function of this type shall return the length of the tag in bytes,
/// or <0 to indicate log should be ignored.
typedef int (mulFtrTagFn_t)(void *pCxt, char *pBuf, int nBufSz,
		const char *psModName, const char *psFnName, int nDepth,
		mulFtrAction_t e);

#ifdef MUL_FTRACE

// Private, don't use directly.
// Thread local, to track function call depth.
extern thread_local int _g_mulFtraceCallDepth;

/** Test to see if f-trace is enabled for the given log module at current
function call depth.

@param __pMod pointer to f-trace module.
*/
#define mul_ftr_shall_log(__pMod)  \
	(_g_mulFtraceCallDepth <= ((__pMod)->nLogLvl))

/** Enter a function.

@param __pMod pointer to f-trace module.
@param args printf-like format string followed by optional argument(s) as
log message.
*/
#define mul_ftr_enter(__pMod, ...)  \
do {  \
	++_g_mulFtraceCallDepth;  \
	if (mul_ftr_shall_log(__pMod)) {  \
		char tagBuf[MUL_FTRACE_TAG_LEN_MAX+1];;  \
		const mulLogger_t *pLogger = (__pMod)->pAonLogger;  \
		int tagLen = ((mulFtrTagFn_t*)(void*)(pLogger->tag_gen_fn))(  \
				pLogger->pTagCxt, tagBuf, MUL_FTRACE_TAG_LEN_MAX+1, \
				(__pMod)->psName, __func__, _g_mulFtraceCallDepth,  \
				eMulFtraceEnter);  \
		if (tagLen >= 0) {  \
			const mulLogAttr_t logAttr = {  \
					__FILE__, __func__, __LINE__, _g_mulFtraceCallDepth };  \
			pLogger->log_mssg_fn( pLogger->pLoggerCxt, &logAttr,  \
					tagLen ? tagBuf : NULL, __VA_ARGS__); }  \
	}  \
} while (0)

/** Exit a function.

@param __pMod: pointer to f-trace module.
@param ...: printf-like format string followed by optional argument(s) as
log message.
*/
#define mul_ftr_exit(__pMod, ...)  \
do {  \
	if (mul_ftr_shall_log(__pMod)) {  \
		char tagBuf[MUL_FTRACE_TAG_LEN_MAX+1];  \
		const mulLogger_t *pLogger = (__pMod)->pAonLogger;  \
		int tagLen = ((mulFtrTagFn_t*)(void*)(pLogger->tag_gen_fn))(  \
				pLogger->pTagCxt, tagBuf, MUL_FTRACE_TAG_LEN_MAX+1, \
				(__pMod)->psName, __func__, _g_mulFtraceCallDepth,  \
				eMulFtraceExit);  \
		if (tagLen >= 0) {  \
			const mulLogAttr_t logAttr = {  \
					__FILE__, __func__, __LINE__, _g_mulFtraceCallDepth };  \
			pLogger->log_mssg_fn(pLogger->pLoggerCxt, &logAttr,  \
					tagLen ? tagBuf : NULL, __VA_ARGS__); }  \
	}  \
	--_g_mulFtraceCallDepth;  \
} while (0)

/** Log a message inside a function.

@param __pMod pointer to f-trace module.
@param args printf-like format string followed by optional argument(s) as
log message.
*/
#define mul_ftr_mssg(__pMod, ...)  \
do {if (mul_ftr_shall_log(__pMod)) {  \
	char tagBuf[MUL_FTRACE_TAG_LEN_MAX+1];  \
	const mulLogger_t *pLogger = (__pMod)->pAonLogger;  \
	int tagLen = ((mulFtrTagFn_t*)(void*)(pLogger->tag_gen_fn))(  \
			pLogger->pTagCxt, tagBuf, MUL_FTRACE_TAG_LEN_MAX+1,  \
			(__pMod)->psName, __func__, _g_mulFtraceCallDepth,  \
			eMulFtraceMssg); \
	if (tagLen >= 0) {  \
		const mulLogAttr_t logAttr = {  \
					__FILE__, __func__, __LINE__, _g_mulFtraceCallDepth };  \
		pLogger->log_mssg_fn(pLogger->pLoggerCxt, &logAttr,  \
				tagLen ? tagBuf : NULL, __VA_ARGS__); }  \
}} while (0)

/// Get the depth of the current function.
#define mul_ftr_get_depth() (_g_mulFtraceCallDepth)

/// Code segment for function call tracing only.
#define MUL_FTRACE_ONLY(__s) __s;

#else

#define mul_ftr_shall_log(mod) (0)

#define mul_ftr_enter(mod, ...) do{}while(0)

#define mul_ftr_exit(mode, ...) do{}while(0)

#define mul_ftr_mssg(mode, ...) do{}while(0)

#define mul_ftr_get_depth() (0)

#define MUL_FTRACE_ONLY(...)

#endif  // MUL_FTRACE

// Using default trace-module {

#define mul_ftr_shall_log_()  \
	(_g_mulFtraceCallDepth <= (g_mulFtraceModDefault.nLogLvl)

#define mul_ftr_enter_(...)  \
mul_ftr_enter(&g_mulFtraceModDefault, __VA_ARGS__)

#define mul_ftr_exit_(...)  \
mul_ftr_exit(&g_mulFtraceModDefault, __VA_ARGS__)

#define mul_ftr_mssg_(...)  \
mul_ftr_mssg(&g_mulFtraceModDefault, __VA_ARGS__)


// } Using default trace-module

// Private, don't use directly. {

// Default logger for tracing.
extern GLOBAL_VAR mulLogger_t _g_mulFtraceLoggerDefault;

// A pre-defined f-trace log module that ignores everything.
extern GLOBAL_VAR mulFtrModule_t g_mulFtraceModNULL;

// A pre-defined f-trace module, for convenience.
extern GLOBAL_VAR mulFtrModule_t g_mulFtraceModDefault;

// } Private.

static inline mulLogger_t *mul_ftr_logger_dflt(void)
{ return &_g_mulFtraceLoggerDefault; }

static inline mulFtrModule_t *mul_ftr_logmod_dflt(void)
{ return &g_mulFtraceModDefault; }

/// An f-trace tag generator function that generates empty tag.
int mul_ftr_tag_empty(void *UNUSED_ARG(pCxt), char *UNUSED_ARG(pBuf),
		int UNUSED_ARG(nBufSz), const char *UNUSED_ARG(psModName),
		const char *UNUSED_ARG(psfnName), int UNUSED_ARG(nDepth),
		mulFtrAction_t UNUSED_ARG(e));

/// An f-trace tag function that generates tags in the format of
/// "depth:modu_name:fn_name: ".
int mul_ftr_tag_name_depth(void *UNUSED_ARG(pCxt), char *pBuf, int nBufSz,
		const char *psModName, const char *psFnName, int nDepth,
		mulFtrAction_t e);

///
typedef struct {
/// Length of the indentation string psIndStr.
/// indentation string psIndStr.
	int nLen;
	const char *psIndStr;

/// Context of the next tag function.
	void *pNxtCxt;

/// 2ndary tag function function.
	mulFtrTagFn_t *pFnTag;
} mulFtrIndStrInfo_t;

/** Tag function that generates tags which combines the following 2:
(1) indentation by function call depth -- generated according to
a mulFtrIndStrInfo_t struct passed in as pCxt:
indentation = call_depth * indentation_string;
(2) a tag generated by another tag function (e.g., function name).

@param pCxt: pointer to a mulFtrIndStrInfo_t object.

@see mulFtrTagFn_t

Note: if the total length of the indentation and the tag generated by
the 2ndary tag function exceeds the max allowed,
some trailing portion of the tag generated by the 2nd tag function or the whole
of it will, and some trailing portion of the indentation may, be cut off.
*/
int mul_ftr_tag_ind1(void *pCxt, char *pBuf, int nBufSz, const char *psModName,
		const char *psFnName, int nDepth, mulFtrAction_t e);

/** Tag function that generates tags which combines the following 2:
(1) indentation by function call depth -- generated according to
a mulFtrIndStrInfo_t struct passed in via pCxt:
indentation = call_depth * indentation_string;
(2) a tag generated by a 2ndary tag function (e.g., function name).

@param pCxt pointer to a mulFtrIndStrInfo_t object.

@see mulFtrTagFn_t

Note: if the total length of the indentation and the tag generated by
the 2ndary tag function exceeds the max allowed,
some trailing portion of the indentation or the whole indentation will be
overwritten by the tag generated by the 2nd tag function;
if the tag generated by the 2nd tag function itself is larger the the max,
some trailing portion of it will be cut off.
*/
int mul_ftr_tag_ind2(void *pCxt, char *pBuf, int nBufSz, const char *psModName,
		const char *psFnName, int nDepth, mulFtrAction_t e);


#ifdef __cplusplus
}
#endif

#endif  // MUL_BASE_LOG_FTRACE_H_
