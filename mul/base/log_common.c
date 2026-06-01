/*
@file log_common.c

*/

#include "mul/base/xio.h"

#include "mul/base/log_common.h"

static void _mul_log_write_buf_null(void *UNUSED_ARG(pCxt),
		const char *UNUSED_ARG(pBuf), int UNUSED_ARG(bufSz))
{}

void *_mulLogFailSafeWriteCxt = (void*)0;
mulBufWriteFn_t *_mul_log_failsafe_write_fn = _mul_log_write_buf_null;

int mul_log_set_failsafe_writer(void *pCxt, mulBufWriteFn_t *pf)
{
	if (pf) {
		_mul_log_failsafe_write_fn = pf;
		_mulLogFailSafeWriteCxt = pCxt;
		return eMulOK;
	}
	_MUL_LOG_FAILSAFE_WRITE_ERR(
			"%s: buf-writer function is null, ignored\n", __func__);
	return eMulErrArg;
}


#ifdef __KERNEL__

void mul_log_write_buf_stderr(void *pCxt, const char *pBuf, int bufSz)
{
	printk("%s", pBuf);
}

#else

#include <unistd.h>

void mul_log_write_buf_stderr(void *pCxt, const char *pBuf, int bufSz)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-result"
	(void)write(STDERR_FILENO, pBuf, bufSz);
#pragma GCC diagnostic pop
}

#endif
