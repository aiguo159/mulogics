/*
@file to_syslog.c

*/

#include "mul/base/log/to_syslog.h"

#include <stdarg.h>
#include <stdio.h>
#include <syslog.h>

#include "mul/base/log_common.h"

// vsyslog() is not part of POSIX.
#ifdef __GNUC__
extern void vsyslog (int __pri, const char *__fmt, __gnuc_va_list __ap)
     __attribute__ ((__format__ (__printf__, 2, 0)));
#else
extern void vsyslog (int __pri, const char *__fmt, va_list __ap);
#endif

/// Maps mul log level to syslog priority.
/// Levels 0-7 map directly (eLogLvlFatal=LOG_EMERG through eLogLvlDbg=LOG_DEBUG).
/// Levels > 7 (eLogLvlVerbose, eLogLvlXtra1, eLogLvlXtra2) are clamped to LOG_DEBUG.
static inline int to_syslog_priority(int lvl)
{
	return (lvl <= LOG_DEBUG) ? lvl : LOG_DEBUG;
}

/// Log-message function using syslog.
void mul_log_mssg_syslog(void *UNUSED_ARG(p), const mulLogAttr_t *pAttr,
		const char *psTag, const char *format, ...)
{
	char buf[MUL_LOG_TO_SYSLOG_BUF_LEN];

	buf[0] = '\0';
	unsigned int pos = 0;

	if (psTag) {
		unsigned int x = snprintf(buf, sizeof(buf), "%s: ", psTag);
		if (x <= 0) { return; }
		if (x >= MUL_LOG_TO_SYSLOG_MAX_TAG) {
			syslog(to_syslog_priority(pAttr->nLvl_), "%s", buf);
			buf[0] = '\0';
		} else {
			pos = x;
		}
	}

	va_list arguments;
	va_start(arguments, format);
	vsnprintf(buf + pos, sizeof(buf) - pos, format, arguments);
	va_end(arguments);

	syslog(to_syslog_priority(pAttr->nLvl_), "%s", buf);
}

/// Log-part function using syslog.
/// @see mulLogWritePartFn_t
void mul_log_part_syslog(void *UNUSED_ARG(p), const char *format, ...)
{
	va_list arguments;
	va_start(arguments, format);
	vsyslog(LOG_USER, format, arguments);
	va_end(arguments);
}

void mul_log_to_syslog_init(const char *psTag, int opt)
{
	openlog(psTag, opt, LOG_USER);
}
