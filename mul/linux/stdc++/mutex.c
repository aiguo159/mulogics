/*
@file mutex.c

*/

#include <linux/mutex.h>

#include "_config.h"

// Verify at compile time that LNX_KNL_MTX_SZ is large enough.
_Static_assert(sizeof(struct mutex) <= LNX_KNL_MTX_SZ,
	"LNX_KNL_MTX_SZ is too small for struct mutex");

void real_mutex_init(struct mutex *mtx)
{
	mutex_init(mtx);
}

void real_mutex_destroy(struct mutex *mtx)
{
	mutex_destroy(mtx);
}
