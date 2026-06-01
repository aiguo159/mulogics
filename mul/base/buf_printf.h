/**
@file buf_printf.h

@brief Utility functions that print a (binary) buffer in human-readable text
format into an output buffer.

@ingroup mulBase
*/

#ifndef MUL_BASE_BUF_PRINTF_H_
#define MUL_BASE_BUF_PRINTF_H_

#include "mul/base/defs.h"
#include "mul/base/printf_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MUL_BUF_PRINT_PFX_MAX 32

/// Type of function that prints a prefix based on buffer starting address
/// pBuf & offset, using printing function pf with context pCtxt.
/// @param outBuf: output buffer to print to.
/// @param len: length of output buffer.
/// @param pBuf: starting address of the buffer to generate prefix for.
/// @param offset: offset of the buffer to generate prefix for.
typedef int (mulBufPrintfPrefixFn_t)(char *outBuf, unsigned len,
		const void *pBuf, int offset);

/// Format-printf a buffer of length uLen starting at pBuf,
/// using printing function pf with context pCtxt.
/// This function buffers output by lines (each line contains output of 16 bytes
/// from raw buffer), and calls pf to print out one line a time.
/// @param pCtxt: context for pf.
/// @param pf: print function.
/// @param fx_fn: line prefix function.
/// @param pBuf: buffer to print.
/// @param uLen: length of data in bytes to print.
void mul_buf_printf(void *pCtxt, mulExtPrintfFn_t *pf,
		mulBufPrintfPrefixFn_t *fx_fn,
		const void *pBuf, unsigned uLen);

/// Print empty prefix.
/// @see mulBufPrintfPrefixFn_t
int mul_printf_fx_empty(char *UNUSED_ARG(outBuf), unsigned UNUSED_ARG(len),
		const void *UNUSED_ARG(pBuf), int UNUSED_ARG(offset));

/// Prints offset in hex as a prefix (e.g., 0x0010),
/// using printing function pf with context pCtxt.
/// @param outBuf: output buffer to print to.
/// @param len: length of output buffer.
int mul_printf_fx_offset(char *outBuf, unsigned len,
		const void *pBuf, int offset);

/// Prints buffer address (pBuf+offset) in hex as a prefix
/// (e.g., 0x7ffec87b7d70), using printing function pf with context pCtxt.
/// @param outBuf: output buffer to print to.
/// @param len: length of output buffer.
int mul_printf_fx_addr(char *outBuf, unsigned len,
		const void *pBuf, int offset);

/// Prints buffer address (pBuf+offset) in hex along with offset as a prefix
/// (e.g., 0x010:0x7ffec87b7d70), using printing function pf with context pCtxt.
/// @param outBuf: output buffer to print to.
/// @param len: length of output buffer.
int mul_printf_fx_addr_offset(char *outBuf, unsigned len,
		const void *pBuf, int offset);

/// Format-print a given buffer up to a given length.
/// Each line is prefixed with the byte-offset of the current line from the
/// beginning of the buffer.
/// @param pBuf: buffer to print.
/// @param uLen: length of data in bytes to print.
void mul_buf_printf_fx_offset(void *pCtxt, mulExtPrintfFn_t *pf,
		const void *pBuf, unsigned uLen);

/// Format-print a given buffer up to a given length.
/// Each line is prefixed with the starting address of the current line.
/// @param pBuf: buffer to print.
/// @param uLen: length of data in bytes to print.
void mul_buf_printf_fx_addr(void *pCtxt, mulExtPrintfFn_t *pf,
		const void *pBuf, unsigned uLen);

/// Format-printf a buffer, same as @see mul_buf_printf() except that it doesn't
/// do per-line buffer and always calls pf directly to do output.
/// It has higher overhead, may be preferable under certain conditions.
void mul_buf_printf_nlb(void *pCtxt, mulExtPrintfFn_t pf,
		mulBufPrintfPrefixFn_t *fx_fn,
		const void *pBuf, unsigned uLen);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif // MUL_BASE_BUF_PRINTF_H_
