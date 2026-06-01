/*
@file logger_printf.c

*/

#include "mul/base/log/logger_printf.h"

#include <stdarg.h>

#include "mul/base/xio.h"

void mul_log_mssg_printf(void *UNUSED_ARG(p), const void *pAttr,
		const char *psTag, const char *format, ...)
{
	if (psTag) {
		MUL_PRINTF("%s: ", psTag);
	}

	va_list arguments;
	va_start(arguments, format);

	MUL_VPRINTF(format, arguments);

	va_end(arguments);

#ifndef __KERNEL__
	MUL_PRINTF("\n");
#endif
}

void mul_log_flush_stdout(void *UNUSED_ARG(p))
{
#ifndef __KERNEL__
	fflush(stdout);
#endif
}

void mul_log_part_printf(void *UNUSED_ARG(p), const char *format, ...)
{
	va_list arguments;
	va_start(arguments, format);
	MUL_VPRINTF(format, arguments);
	va_end(arguments);
}

void mul_log_seq_done_printf(void *pCtxt)
{
#ifndef __KERNEL__
	MUL_PRINTF("\n");
#endif
}
