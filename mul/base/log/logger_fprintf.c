/*
@file logger_fprintf.c

*/

#include <stdarg.h>
#include <stdio.h>

#include "mul/base/log/logger_fprintf.h"

void mul_log_mssg_fprintf(void *fp, const void *pAttr,
		const char *psTag, const char *format, ...)
{
	if (psTag) {
		fprintf((FILE*)fp, "%s: ", psTag);
	}

	va_list arguments;
	va_start(arguments, format);
	vfprintf((FILE*)fp, format, arguments);
	va_end(arguments);

	fprintf((FILE*)fp, "\n");
}

void mul_log_part_fprintf(void *fp, const char *format, ...)
{
	va_list arguments;
	va_start(arguments, format);
	vfprintf((FILE*)fp, format, arguments);
	va_end(arguments);
}

void mul_log_seq_done_fprintf(void *fp)
{
	fprintf((FILE*)fp, "\n");
}

void mul_log_flush_file(void *fp)
{
	if (fp) {
		fflush((FILE*)fp);
	}
}
