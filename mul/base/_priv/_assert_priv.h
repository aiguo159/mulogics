/*
@file _assert_priv.h
*/

// included in log.hpp within namespace mul.
#ifndef MUL_BASE_PASSERT_H_
#error "This header file is for inclusion in passert.h, must not be used outside of that."
#endif

extern mulAssertLogger_t _g_mulAssertLogger;

#define _MUL_ASSERT_LOG(...)  \
_g_mulAssertLogger.pf_assert_log(_g_mulAssertLogger.pCtxt, __VA_ARGS__)

#define _MUL_ASSERT_LOG_MSG(...)  \
_g_mulAssertLogger.pf_assert_msg_log(_g_mulAssertLogger.pCtxt, __VA_ARGS__)

#define _MUL_PROG_ERR_LOG(...)  \
_g_mulAssertLogger.pf_prog_err_log(_g_mulAssertLogger.pCtxt, __VA_ARGS__);
