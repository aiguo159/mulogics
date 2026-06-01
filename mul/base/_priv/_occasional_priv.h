/*
@file _occasional_priv.h
*/

// included in log.hpp within namespace mul.
#ifndef MUL_BASE_OCCASIONAL_H_
#error "This header file is for inclusion in occasional.h, must not be used outside of that."
#endif

#ifndef MUL_MK_VAR_NAME
#define MUL_MK_VAR_NAME(x,y) _MUL_MK_VAR_NAME_CONCAT(x,y)
#define _MUL_MK_VAR_NAME_CONCAT(x,y) x##y
#endif

#define _MUL_OCC_ONCE_CNTR MUL_MK_VAR_NAME(_mulOccOnce_, __LINE__)

#define _MUL_OCC_EVERY_N_CNTR MUL_MK_VAR_NAME(_mulOccEveryN_, __LINE__)

#define _MUL_OCC_FIRST_N_CNTR MUL_MK_VAR_NAME(_mulOccFirstN_, __LINE__)

#define _MUL_OCC_AFTER_N_CNTR MUL_MK_VAR_NAME(_mulOccAfterN_, __LINE__)
