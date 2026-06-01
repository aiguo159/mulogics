/*
@file _log.h

Private definitions for Mul C-Logging.

*/

#ifndef MUL_BASE__PRIV__LOG_H_
#define MUL_BASE__PRIV__LOG_H_

// included in log.h.
#ifndef MUL_BASE_LOG_H_
#error "This header file is for inclusion in log.h, "  \
		"must not be used outside of that."
#endif

#ifdef __KERNEL__

// When using printk() to print out message, each call will end with a new line.
// We want to have everything in one message, so we put everything in one call
// by adding "%s: " format in front of caller-provided fmt; consequence of that
// is fmt must be a string literal.
#define _mul_log_do(__pLogger, __pMod, __logLvl, __nLvl, fmt, ...)   \
do { \
	if ((__logLvl) >= (__nLvl)) { \
		mulLogger_t *_pLgr = (mulLogger_t*)(__pLogger);  \
		mulLogModule_t *_pMd = (mulLogModule_t*)(__pMod);  \
		static const mulLogAttr_t _logAttr = {  \
				__FILE__, __func__, __LINE__, __nLvl };  \
		char tagBuf[MUL_LOG_TAG_LEN_MAX]; int tagLen;  \
		void *pXt = _pLgr->get_cxt_fn(_pLgr, _pMd,  \
				&_logAttr, tagBuf, MUL_LOG_TAG_LEN_MAX, &tagLen);  \
		if (pXt) {  \
			if (tagLen > 0) {  \
				_pLgr->log_part_fn(pXt, "%s: " fmt, tagBuf, ##__VA_ARGS__);  \
			} else {  \
				_pLgr->log_part_fn(pXt, fmt, ##__VA_ARGS__);  \
			}  \
		}  \
	}  \
} while(0)

#define _mul_log_do_v(__pLogger, __pMod, __logLvl, __nLvl, fmt, ...)   \
do { \
	if ((__logLvl) >= (__nLvl)) { \
		mulLogger_t *_pLgr = (mulLogger_t*)(__pLogger);  \
		mulLogModule_t *_pMd = (mulLogModule_t*)(__pMod);  \
		const mulLogAttr_t _logAttr = {  \
				__FILE__, __func__, __LINE__, __nLvl };  \
		char tagBuf[MUL_LOG_TAG_LEN_MAX]; int tagLen;  \
		void *pXt = _pLgr->get_cxt_fn(_pLgr, _pMd,  \
				&_logAttr, tagBuf, MUL_LOG_TAG_LEN_MAX, &tagLen);  \
		if (pXt) {  \
			if (tagLen > 0) {  \
				_pLgr->log_part_fn(pXt, "%s: " fmt, tagBuf, ##__VA_ARGS__);  \
			} else {  \
				_pLgr->log_part_fn(pXt, fmt, ##__VA_ARGS__);  \
			}  \
		}  \
	}  \
} while(0)

/// Log a buffer -- print a (binary) buffer in human-readable format.
#define _mul_log_buf_do(__pLogger, __pMod, __nLvl, __pBuf, __uLen, fmt, ...)  \
do { \
	mulLogger_t *_pLgr = (mulLogger_t*)(__pLogger);  \
	mulLogModule_t *_pMd = (mulLogModule_t*)(__pMod);  \
	char tagBuf[MUL_LOG_TAG_LEN_MAX]; int tagLen;  \
	static const mulLogAttr_t _logAttr = {  \
			__FILE__, __func__, __LINE__, __nLvl };  \
	void *pXt = _pLgr->get_cxt_fn(_pLgr, _pMd,  \
			&_logAttr, tagBuf, MUL_LOG_TAG_LEN_MAX, &tagLen);  \
	if (pXt) {  \
		if (tagLen > 0) {  \
			_pLgr->log_part_fn(pXt, "%s: " fmt, tagBuf, ##__VA_ARGS__);  \
		} else {  \
			_pLgr->log_part_fn(pXt, fmt, ##__VA_ARGS__);  \
		}  \
		_pLgr->buf_printf_fn(pXt, _pLgr->log_part_fn, __pBuf, __uLen);  \
		_pLgr->log_seq_done_fn(pXt);  \
	}  \
} while(0)

/// Log a buffer -- print a (binary) buffer in human-readable format.
#define _mul_log_buf_do_v(__pLogger, __pMod, __nLvl, __pBuf, __uLen, fmt, ...) \
do { \
	mulLogger_t *_pLgr = (mulLogger_t*)(__pLogger);  \
	mulLogModule_t *_pMd = (mulLogModule_t*)(__pMod);  \
	char tagBuf[MUL_LOG_TAG_LEN_MAX]; int tagLen;  \
	const mulLogAttr_t _logAttr = {  \
			__FILE__, __func__, __LINE__, __nLvl };  \
	void *pXt = _pLgr->get_cxt_fn(_pLgr, _pMd,  \
			&_logAttr, tagBuf, MUL_LOG_TAG_LEN_MAX, &tagLen);  \
	if (pXt) {  \
		if (tagLen > 0) {  \
			_pLgr->log_part_fn(pXt, "%s: " fmt, tagBuf, ##__VA_ARGS__);  \
		} else {  \
			_pLgr->log_part_fn(pXt, fmt, ##__VA_ARGS__);  \
		}  \
		_pLgr->buf_printf_fn(pXt, _pLgr->log_part_fn, __pBuf, __uLen);  \
		_pLgr->log_seq_done_fn(pXt);  \
	}  \
} while(0)

#else

/* Log a message.
@param __pLogger: logger.
@param __pMod: pointer to the log module.
@param __logLvl: configured log level.
@param __nLvl: log severity level of this message.
@param __fmt: additional (message) arguments in the same format as printf().
*/
#define _mul_log_do(__pLogger, __pMod, __logLvl, __nLvl, ...)   \
do { \
	if ((__logLvl) >= (__nLvl)) { \
		mulLogger_t *_pLgr = (mulLogger_t*)(__pLogger);  \
		mulLogModule_t *_pMd = (mulLogModule_t*)(__pMod);  \
		static const mulLogAttr_t _logAttr = {  \
				__FILE__, __func__, __LINE__, __nLvl };  \
		char tagBuf[MUL_LOG_TAG_LEN_MAX]; int tagLen;  \
		void *pXt = _pLgr->get_cxt_fn(_pLgr, _pMd,  \
				&_logAttr, tagBuf, MUL_LOG_TAG_LEN_MAX, &tagLen);  \
		if (pXt) {  \
			_pLgr->log_mssg_fn(pXt, &_logAttr,  \
					(tagLen > 0) ? tagBuf : NULL, __VA_ARGS__);  \
		}  \
	}  \
} while(0)

#define _mul_log_do_v(__pLogger, __pMod, __logLvl, __nLvl, ...)   \
do { \
	if ((__logLvl) >= (__nLvl)) { \
		mulLogger_t *_pLgr = (mulLogger_t*)(__pLogger);  \
		mulLogModule_t *_pMd = (mulLogModule_t*)(__pMod);  \
		const mulLogAttr_t _logAttr = {  \
				__FILE__, __func__, __LINE__, __nLvl };  \
		char tagBuf[MUL_LOG_TAG_LEN_MAX]; int tagLen;  \
		void *pXt = _pLgr->get_cxt_fn(_pLgr, _pMd,  \
				&_logAttr, tagBuf, MUL_LOG_TAG_LEN_MAX, &tagLen);  \
		if (pXt) {  \
			_pLgr->log_mssg_fn(pXt, &_logAttr,  \
					(tagLen > 0) ? tagBuf : NULL, __VA_ARGS__);  \
		}  \
	}  \
} while(0)

/// Log a buffer -- print a (binary) buffer in human-readable format.
#define _mul_log_buf_do(__pLogger, __pMod, __nLvl, __pBuf, __uLen, ...)  \
do { \
	mulLogger_t *_pLgr = (mulLogger_t*)(__pLogger);  \
	mulLogModule_t *_pMd = (mulLogModule_t*)(__pMod);  \
	char tagBuf[MUL_LOG_TAG_LEN_MAX]; int tagLen;  \
	static const mulLogAttr_t _logAttr = {  \
			__FILE__, __func__, __LINE__, __nLvl };  \
	void *pXt = _pLgr->get_cxt_fn(_pLgr, _pMd,  \
			&_logAttr, tagBuf, MUL_LOG_TAG_LEN_MAX, &tagLen);  \
	if (pXt) {  \
		_pLgr->log_seq_start_fn(pXt, &_logAttr,  \
				(tagLen > 0) ? tagBuf : NULL, __VA_ARGS__);  \
		_pLgr->buf_printf_fn(pXt, _pLgr->log_part_fn, __pBuf, __uLen);  \
		_pLgr->log_seq_done_fn(pXt);  \
	}  \
} while(0)

/// Log a buffer -- print a (binary) buffer in human-readable format.
#define _mul_log_buf_do_v(__pLogger, __pMod, __nLvl, __pBuf, __uLen, ...)  \
do { \
	mulLogger_t *_pLgr = (mulLogger_t*)(__pLogger);  \
	mulLogModule_t *_pMd = (mulLogModule_t*)(__pMod);  \
	char tagBuf[MUL_LOG_TAG_LEN_MAX]; int tagLen;  \
	const mulLogAttr_t _logAttr = {  \
			__FILE__, __func__, __LINE__, __nLvl };  \
	void *pXt = _pLgr->get_cxt_fn(_pLgr, _pMd,  \
			&_logAttr, tagBuf, MUL_LOG_TAG_LEN_MAX, &tagLen);  \
	if (pXt) {  \
		_pLgr->log_seq_start_fn(pXt, &_logAttr,  \
				(tagLen > 0) ? tagBuf : NULL, __VA_ARGS__);  \
		_pLgr->buf_printf_fn(pXt, _pLgr->log_part_fn, __pBuf, __uLen);  \
		_pLgr->log_seq_done_fn(pXt);  \
	}  \
} while(0)

#endif

#define mul_log_eLogLvlAlways    mul_log_ALWAYS
#define mul_log_eLogLvlFatal     mul_log_FATAL
#define mul_log_eLogLvlAlert     mul_log_ALERT
#define mul_log_eLogLvlCritical  mul_log_CRITICAL
#define mul_log_eLogLvlError     mul_log_ERROR
#define mul_log_eLogLvlWarning   mul_log_WARNING
#define mul_log_eLogLvlNotice    mul_log_NOTICE
#define mul_log_eLogLvlInfo      mul_log_INFO
#define mul_log_eLogLvlDbg       mul_log_DBG
#define mul_log_eLogLvlVerbose   mul_log_VERBOSE
#define mul_log_eLogLvlXtra1     mul_log_XTRA_1
#define mul_log_eLogLvlXtra2     mul_log_XTRA_2
#define mul_log_eLogLvlLowest    mul_log_LOWEST

#define mul_dbg_eLogLvlAlways    mul_dbg_ALWAYS
#define mul_dbg_eLogLvlFatal     mul_dbg_FATAL
#define mul_dbg_eLogLvlAlert     mul_dbg_ALERT
#define mul_dbg_eLogLvlCritical  mul_dbg_CRITICAL
#define mul_dbg_eLogLvlError     mul_dbg_ERROR
#define mul_dbg_eLogLvlWarning   mul_dbg_WARNING
#define mul_dbg_eLogLvlNotice    mul_dbg_NOTICE
#define mul_dbg_eLogLvlInfo      mul_dbg_INFO
#define mul_dbg_eLogLvlDbg       mul_dbg_DBG
#define mul_dbg_eLogLvlVerbose   mul_dbg_VERBOSE
#define mul_dbg_eLogLvlXtra1     mul_dbg_XTRA_1
#define mul_dbg_eLogLvlXtra2     mul_dbg_XTRA_2
#define mul_dbg_eLogLvlLowest    mul_dbg_LOWEST


#ifdef __cplusplus
extern "C" {
#endif

extern GLOBAL_INV const mulLogger_t _g_mulLoggerNull;

extern GLOBAL_VAR mulLogger_t _g_mulLoggerDefault;

extern GLOBAL_INV const mulLogModule_t _g_mulLogModNull;

extern GLOBAL_VAR mulLogModule_t _g_mulLogModDefault;

extern GLOBAL_VAR mulLogModule_t _g_mulLogMod4Mul;

/// Returns the default log module for MUL internal use.
static inline mulLogModule_t *_MUL_LOG_MOD(void)
{ return &_g_mulLogMod4Mul; }

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // MUL_BASE__PRIV__LOG_H_
