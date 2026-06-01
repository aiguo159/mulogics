/*

*/

#include "mul/base/constructor_pri.h"
#include "mul/base/constructor_pri_unit_fns.h"
#include "mul/base/ku_main.h"
#include "mul/base/simp_unit.h"
#include "mul/base/xio.h"

static int nx = 10;
static int ny = 20;

CONSTRUCTOR(cfb)
{
	MUL_UT_PRINTF("here we go: %s\n", __func__);
}

CONSTRUCTOR(cf_more)
{
	MUL_UT_PRINTF("here we go: %s\n", __func__);
}

CONSTRUCTOR_PRI(pfx, 200)
{
	nx = 200;
	ny = 210;
	MUL_UT_PRINTF("here we go: 200: %s\n", __func__);
}

CONSTRUCTOR(cfx)
{
	MUL_UT_PRINTF("here we go: %s\n", __func__);
}

CONSTRUCTOR_PRI(pfb, 300)
{
	ny = 300;
	MUL_UT_PRINTF("here we go: 300: %s\n", __func__);
}

CONSTRUCTOR_PRI(pfz, 250)
{
	nx = 250;
	ny = 220;
	MUL_UT_PRINTF("here we go: 250: %s\n", __func__);
}

DESTRUCTOR(df_1)
{
	MUL_UT_PRINTF("here we go: %s\n", __func__);
}

DESTRUCTOR_PRI(dfx, 200)
{
	nx = 365;
	MUL_UT_PRINTF("%s: 200\n", __func__);
}

DESTRUCTOR_PRI(dfy, 300)
{
	nx = 301;
	ny = 302;
	MUL_UT_PRINTF("%s: 300\n", __func__);
}

DESTRUCTOR_PRI(dfz, 250)
{
	ny = 379;
	MUL_UT_PRINTF("%s: 250\n", __func__);
}

KU_MAIN({
	MUL_UT_PRINTF("st: nx=%d, ny=%d\n", nx, ny);

	LNX_KNL_ONLY(mul_constructors_run();)

	MUL_UT_PRINTF("nx=%d, ny=%d\n", nx, ny);
	LNX_KNL_ONLY(
		mul_destructors_run();
		mul_destructor_pri_run();
	)
	return 0;
})
