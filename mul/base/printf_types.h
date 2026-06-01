/**
@file printf_types.h

@brief Printf-like format-printing function type definitions.

@ingroup mulBase
*/

#ifndef MUL_BASE_PRINTF_TYPES_H_
#define MUL_BASE_PRINTF_TYPES_H_

#include <stdarg.h>

#include "mul/base/defs.h"

/// Type of function that takes printf() like arguments.
/// @return: number of bytes written, or negative on error.
typedef int(stdPrintfFn_t)(const char* format, ...) FORMAT_PRINTF(1, 2);

/// Type of "extended printf" function: printf like function which takes
/// printf() like arguments and one additional void pointer.
/// @return: number of bytes written, or negative on error.
typedef int(mulExtPrintfFn_t)(void* pCtxt, const char* format, ...)
	FORMAT_PRINTF(2, 3);

/// Type of a vprintf like function which takes one void pointer and
/// then vprintf() like arguments.
/// @return: number of bytes written, or negative on error.
typedef int(mulExtVprintfFn_t)(void* pCtxt, const char* format, va_list ap)
	FORMAT_PRINTF(2, 0);

/// Type of function that format-print some given data.
///@param pCtxt: context to be passed to fn_printf.
///@param fn_printf: print function which will do the actual printing.
///@param pData: pointer to data to be printed.
typedef int(mulDataPrintFn_t)(
	void* pCtxt, mulExtPrintfFn_t fn_printf, const void* pData);

/// Type of function that format-print some given data with specific length.
///@param pCtxt: context to be passed to fn_printf.
///@param fn_printf: print function which will do the actual printing.
///@param pData: pointer to data to print.
///@param uLen: length of the data.
typedef int(mulDataLenPrintFn_t)(void* pCtxt, mulExtPrintfFn_t fn_printf,
	const void* pData, unsigned int uLen);

#endif // MUL_BASE_PRINTF_TYPES_H_
