/*
@file log4c.cpp

*/

#include "mul/base/log4c.hpp"

#include <cstdarg>
#include <cstdio>
#include <functional>

#include "mul/base/sio/buf_hrf.hpp"

namespace mul {
namespace log {

static constexpr unsigned int LOG4C_LOG_BUF_SZ = C_LOG_BUF_SZ;

extern "C" {

static void *l4c_tag_n_ctxt(mulLogger_t *pLogger, mulLogModule_t *pMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz, int *tagLen)
{
	return (static_cast<Logger*>(pLogger->pLoggerCxt))->log_strm(
			static_cast<const LogModule*>(pMod->pXt), *pAttr);
}

static void l4c_seq_start(void *pXt, const mulLogAttr_t * /* pAttr */,
		const char * /* psTag */, const char *fmt, ...)
{
	char buf[LOG4C_LOG_BUF_SZ];
	va_list args;
	va_start(args, fmt);
	int n = vsnprintf(buf, LOG4C_LOG_BUF_SZ, fmt, args);
	va_end(args);
	if (n > 0) { (*(static_cast<LogStrm*>(pXt)))() << buf << "\n"; }
}

static void l4c_mssg(void *pXt, const mulLogAttr_t * /* pAttr */,
		const char * /* psTag */, const char *fmt, ...)
{
	char buf[LOG4C_LOG_BUF_SZ];
	va_list args;
	va_start(args, fmt);
	int n = vsnprintf(buf, LOG4C_LOG_BUF_SZ, fmt, args);
	va_end(args);
	if (n > 0) { (*(static_cast<LogStrm*>(pXt)))() << buf; }
	(static_cast<LogStrm*>(pXt))->eol();
}

static void l4c_flush(void *pXt)
{
	static_cast<Logger*>(pXt)->flush();
}

static void l4c_seq_done(void *pXt)
{
	static_cast<LogStrm*>(pXt)->eol();
}

static void l4c_print_buf(void *pXt, mulLogPrintfFn_t *pf,
		const void *pBuf, unsigned int uLen)
{
	mul::sio::PrintBufFn_t *buf_pf = reinterpret_cast<mul::sio::PrintBufFn_t*>(
			reinterpret_cast<void (*)()>(pf));
	buf_pf((*(static_cast<LogStrm*>(pXt)))(), pBuf, uLen);
}

}  // extern "C"

void l4c_setup(mulLogger_t *cl, Logger *pl)
{
	cl->get_cxt_fn = l4c_tag_n_ctxt;
	cl->pTagCxt = nullptr;  // not used.
	cl->tag_gen_fn = mul_logtag_null;  // not used.
	cl->pLoggerCxt = pl;
	cl->log_mssg_fn = l4c_mssg;
	cl->log_flush_fn = l4c_flush;
	cl->log_seq_start_fn = l4c_seq_start;
	// We don't use the log_part_fn from mulLogger_t, use it to store
	// the buf_print_fn_ function from C++ Logger instead.
	cl->log_part_fn = reinterpret_cast<mulLogWritePartFn_t*>(
			reinterpret_cast<void (*)()>(pl->buf_print_fn()));
	cl->log_seq_done_fn = l4c_seq_done;
	cl->buf_printf_fn = l4c_print_buf;
}

}  // namespace log
}  // namespace mul
