#include "mul/base/constructor.h"
#include "mul/base/constructor_pri.h"
//#include "mul/base/printf_fn.h"
#include "mul/base/simp_unit.h"

CONSTRUCTOR(cfy)
{
	MUL_UT_PRINTF("here we go: %s\n", __func__);
}

CONSTRUCTOR_PRI(pfe, 200)
{
	MUL_UT_PRINTF("here we go: 200: %s\n", __func__);
}

CONSTRUCTOR(cfa)
{
	MUL_UT_PRINTF("here we go: %s\n", __func__);
}

CONSTRUCTOR_PRI(pfy, 300)
{
	MUL_UT_PRINTF("here we go: 300: %s\n", __func__);
}

CONSTRUCTOR_PRI(pfa, 250)
{
	MUL_UT_PRINTF("here we go: 250: %s\n", __func__);
}

DESTRUCTOR_PRI(pdfx, 200)
{
	MUL_UT_PRINTF("here we go: 200: %s\n", __func__);
}

DESTRUCTOR_PRI(pdfy, 120)
{
	MUL_UT_PRINTF("here we go: 120: %s\n", __func__);
}

DESTRUCTOR_PRI(pdfz, 150)
{
	MUL_UT_PRINTF("here we go: 150: %s\n", __func__);
}
