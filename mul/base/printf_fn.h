/**
@file printf_fn.h

@brief Additional printf-like format-printing functions

@ingroup mulBase
*/

#ifndef MUL_BASE_PRINTF_FN_H_
#define MUL_BASE_PRINTF_FN_H_

#include "mul/base/defs.h"

// The following macros help do multiple snprintf() into a buffer
//   without needing to check return value every time.
// Howwever, they may return inside the macro -- this is by design.
// Please understand how they work before using them.

/// "Enhanced" snprintf -- same signature as snprintf.
/// It will return and get out of the calling function context on error
///   or when there is no more space left in buffer.
/// @param pOutBuf: buffer to print to.
/// @param nBufSz: size of buffer.
/// @param format: format string & additional data.
/// After this macro call, either it returns <0 on error, or (nBufSz-1) (full);
///   or, it adjusts: pOutBuf to the next available position in pOutBuf,
///   nBufSz to the available buffer size (original nBufSz - #bytes_written,
///   excluding '\0').
/// Use this to do a series of snprintf() without needing to check its return
///   every time.
#define MUL_SNPRINTF(pOutBuf, nBufSz, ...)  \
do {  \
	int _mul_rtn = snprintf(pOutBuf, nBufSz, __VA_ARGS__);  \
	if (_mul_rtn < 0) { return _mul_rtn; }  \
	if (_mul_rtn < nBufSz) { nBufSz -= _mul_rtn; pOutBuf += _mul_rtn; }  \
	else { return nBufSz - 1; }  \
} while (0)

/// Similar to MUL_SNPRINTF(), except doesn't return any value.
/// @see MUL_SNPRINTF
#define MUL_SNPRINTF_N(pOutBuf, nBufSz, ...)  \
do {  \
	int _mul_rtn = snprintf(pOutBuf, nBufSz, __VA_ARGS__);  \
	if (_mul_rtn < 0) { return; }  \
	if (_mul_rtn < (int)nBufSz) { nBufSz -= (TYPE_OF(nBufSz))(_mul_rtn);  \
		pOutBuf += _mul_rtn; }  \
	else { return; }  \
} while (0)

/// Similar to MUL_SNPRINTF(), returns any value __x on error.
/// @see MUL_SNPRINTF
#define MUL_SNPRINTF_X(__x, pOutBuf, nBufSz, ...)  \
do {  \
	int _mul_rtn = snprintf(pOutBuf, nBufSz, __VA_ARGS__);  \
	if (_mul_rtn < 0) { return __x; }  \
	if (_mul_rtn < (int)nBufSz) { nBufSz -= (TYPE_OF(nBufSz))(_mul_rtn);  \
		pOutBuf += _mul_rtn; }  \
	else { return __x; }  \
} while (0)


#ifdef __cplusplus
extern "C" {
#endif

/// A printf-like function that doesn't print anything, type of stdPrintfFn_t.
int mul_dummy_printf(const char *UNUSED_ARG(format), ...) FORMAT_PRINTF(1, 2);

/// Extended printf function that doesn't print anything, type mulExtPrintfFn_t.
int mul_dummy_ext_printf(void *UNUSED_ARG(pd),
		const char *UNUSED_ARG(format), ...) FORMAT_PRINTF(2, 3);

/// Extended printf function, type of mulExtPrintfFn_t.
int mul_ext_printf(void *UNUSED_ARG(fd), const char *format, ...)
		FORMAT_PRINTF(2, 3);

#ifdef __cplusplus
}  // extern "C"
#endif

#ifndef __KERNEL__

/// Extended fprintf function that prints to a file, type of mulExtPrintfFn_t.
/// @param fd file pointer (FILE*)
int mul_ext_fprintf(void *fd, const char *format, ...) FORMAT_PRINTF(2, 3);

#endif  // __KERNEL__

/// Structure to support "extended" snprintf.
typedef struct{
	char *psBuf;
	int nBufLen;
	int nLastPos;
} mulExtSnprintfData_t;


#define MUL_EXT_SNPRINT_DATA_INIT(buf, len)  \
{ .psBuf = buf, .nBufLen = len, .nLastPos = 0 }


#ifdef __cplusplus
extern "C" {
#endif

/** Initialize data block that will be passed to mul_ext_snprintf().

@param px pointer to the data block to initialize.
@param pb pointer to the buffer for mul_ext_snprintf() to print to.
@param n size of the buffer, in bytes.

When first initialized, printing will start at position 0.
*/
static inline void mul_ext_snp_data_init(mulExtSnprintfData_t *px,
		char *pb, int n) {
	px->psBuf = pb; px->nBufLen = n; px->nLastPos = 0;
}

/// Reset position pointer so next printing will start at position 0.
static inline void mul_ext_snp_data_reset(mulExtSnprintfData_t *px) {
	px->nLastPos = 0;
}

/** Extended snprintf function.
@param pd pointer to a mulExtSnprintfData_t structure.
*/
int mul_ext_snprintf(void *pd, const char *format, ...) FORMAT_PRINTF(2, 3);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // MUL_BASE_PRINTF_FN_H_
