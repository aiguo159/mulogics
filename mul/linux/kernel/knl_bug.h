/*
@file knl_bug.h

@ingroup mulLnxKnl

*/

#ifndef MUL_BASE_LINUX__KNL_PASSERT_H_
#define MUL_BASE_LINUX__KNL_PASSERT_H_

#ifdef __KERNEL__

#ifdef __cplusplus
extern "C" {
#endif

void lnx_knl_warn(void);

void lnx_knl_bug(void);

void lnx_knl_warn_msg(const char *fmt, ...);

void lnx_knl_bug_msg(const char *fmt, ...);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // __KERNEL__

#endif  // MUL_BASE_LINUX__KNL_PASSERT_H_
