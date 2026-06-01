/*
@file printf_fn.c

*/

#include <stdarg.h>

#include "mul/base/printf_fn.h"
#include "mul/base/vc_warn.h"
#include "mul/base/xio.h"

/*
warning C4996: 'vsnprintf': This function or variable may be unsafe. Consider
using vsnprintf_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS.
*/
VC_WARN_DISABLE(4996)

int mul_dummy_printf(const char *UNUSED_ARG(format), ...) { return 0; }

int mul_dummy_ext_printf(void *UNUSED_ARG(pd), const char *UNUSED_ARG(format),
		...)
{
	return 0;
}

int mul_ext_printf(void *UNUSED_ARG(fd), const char *format, ...)
{
	int n;
	va_list arguments;
	va_start(arguments, format);

	n = MUL_VPRINTF(format, arguments);

	va_end(arguments);

	return n;
}

#ifndef __KERNEL__

int mul_ext_fprintf(void *fd, const char *format, ...)
{
	int n;
	va_list arguments;
	va_start(arguments, format);

	n = vfprintf((FILE *)fd, format, arguments);

	va_end(arguments);

	return n;
}

#endif // __KERNEL__

int mul_ext_snprintf(void *pd, const char *format, ...)
{
	mulExtSnprintfData_t *px = (mulExtSnprintfData_t *)pd;

	if (px->nBufLen > px->nLastPos) {
		int ny;
		size_t nx = (size_t)(px->nBufLen - px->nLastPos);
		va_list arguments;
		va_start(arguments, format);
		ny = vsnprintf(&px->psBuf[px->nLastPos], nx, format, arguments);
		va_end(arguments);

		// < 0: error; == 0: nothing written, nothing to adjust in px.
		if (ny <= 0) { return ny; }

		if (ny >= (int)nx) {
			px->nLastPos = px->nBufLen;
			return (int)nx - 1;
		}

		px->nLastPos += ny;
		return ny;
	}
	return 0;
}
