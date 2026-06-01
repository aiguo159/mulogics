#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
//#include <time.h>
#include <sys/time.h>

/** Type of tag-generator function that generates tags for logging.

@param pCxt tag function context.
@param pBuf buffer to write the tag to.
@param nBufSz max # of bytes that can be to write to the buffer (including
	terminating '\0').
@param psName name of log module.
@param nLvl log level (of the log message).

@return >=0: length of the tag in bytes, NOT including terminating '\0';
	< 0: ignore this log, useful for implementing log filtering.
*/
typedef int (mulLogCtxFn_t)(void *pCxt, char *pBuf, int nBufSz,
		const char *psName, int nLvl);

/** Type of function that writes a log message.

@param pCxt pointer to logger's context data.
@param psTag message tag.
@param nLen length of the tag, in bytes.
@param format format string as printf(), followed by variable numbers of
	arguments.
*/
typedef void (mulLogWriteMssgFn_t)(void *pCxt, const char *psTag, int nLen,
		const char *format, ...);

/// Type of "flush" function to commit logs that are buffered.
typedef void (mulLogFlushFn_t)(void *pCxt);

/// Definition of a logger.
typedef struct _mulLogger {
/// Pointer to tag function specific data (context).
	void *pTagCxt;

/// Log-tag generator function.
	mulLogCtxFn_t *get_cxt_fn;

/// Pointer to logger specific data (context).
	void *pLoggerCxt;

/// Function to log a message.
	mulLogWriteMssgFn_t *log_mssg_fn;

/// Log flush function.
	mulLogFlushFn_t *log_flush_fn;

} mulLogger_t;

// A log-tag generator that generates tags in the format of "LOG:nmae:lvl: ".
int mul_logtag_log_name_lvl(void *pCxt, char *pBuf, int nBufSz,
		const char *psName, int nLvl)
{
	int nx = snprintf(pBuf, nBufSz, "LOG:%s:%d", psName, nLvl);
	return (nx >= nBufSz) ? nBufSz - 1 : nx;
}

typedef struct {
	char *buf;
	int len;
} logBuf_t;

void log_2_buf(void *pCxt, const char *psTag, int nLen, const char *format, ...)
{
	logBuf_t *lb = (logBuf_t*)pCxt;

	int nx;
	char *buf = lb->buf;
	if (nLen > 0) {
		nx = snprintf(buf, lb->len, "%s: ", psTag);
		if (nx <0){ return; }
	}

	va_list arguments;
	va_start(arguments, format);

	int nRemain = lb->len - nx;
	nx = vsnprintf(&buf[nx], nRemain, format, arguments );

	va_end( arguments );

	if (nx < 0) { return; }

	snprintf(&buf[nx], nRemain - nx, "\n");
}

static uint64_t GetTimeInUs()
{
	struct timeval tv;
	gettimeofday(&tv,NULL);
	return tv.tv_sec*(uint64_t)1000000+tv.tv_usec;
}

int main(int argc, const char *argv[])
{
	int nc = 0;
	if (argc > 1) { sscanf(argv[1], "%d", &nc); }
	if (nc < 1) { nc = 10000; }

	char buf[256];
	logBuf_t lb = {.buf = buf, .len = sizeof(buf) };

	mulLogger_t lm = {
		.pTagCxt = NULL,
		.get_cxt_fn = mul_logtag_log_name_lvl,
		.pLoggerCxt = &lb,
		.log_mssg_fn = log_2_buf,
		.log_flush_fn = NULL
	};
	const char *name = "MUL";

	uint64_t t0 = GetTimeInUs();
	for (int i = 0; i < nc; ++i) {
		char tag[32];
		int nx = lm.get_cxt_fn(lm.pTagCxt, tag, 32, name, 5);
		lm.log_mssg_fn(lm.pLoggerCxt, tag, nx, "something important: %d, more",
				i);
	}
	printf("time 3: %d\n", (int)(GetTimeInUs() - t0));

	return 0;
}
