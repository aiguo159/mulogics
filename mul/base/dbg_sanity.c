#include "mul/base/defs.h"
#include "mul/base/ku_main.h"
#include "mul/base/xio.h"

int fn(int UNUSED_ARG(n0), int DBG_ARG(n1))
{
	DBG_VAR(int, nx);
	DBG_VARX(int, ny, 3);
	DBG_ONLY(nx = 2);
	DBG_ONLY(MUL_PRINTF("dbg vars: n1=%d, nx=%d, ny=%d\n", n1, nx, ny));

	NDBG_ONLY(int nTest = 101;)

	IF_DBG_ELSE({MUL_PRINTF("dbg vars: n1=%d, nx=%d, ny=%d\n", n1, nx, ny);},
			{MUL_PRINTF("ndbg: test=%d\n", nTest);})

	return 0;
}

KU_MAIN({
	return fn(1, 0);
});
