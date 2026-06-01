#include <stdio.h>
#include <string.h>

#include "mul/base/printf_fn.h"
#include "mul/base/simp_unit.h"

TEST_PREPARE(eMulUtContinueOnFail);

#define BUF_SZ 128

TEST_XF(t_snp, pCtxt,
	mulExtSnprintfData_t *pd = (mulExtSnprintfData_t *)pCtxt;
	int i;
	TEST_EQ(8, mul_ext_snprintf(pd, "12345678"));
	// fill-up the buffer
	for (i = 1; i < (BUF_SZ +7)/ 8; ++i) {
		mul_ext_snprintf(pd, "12345678");
	}
	TEST_EQ(0, mul_ext_snprintf(pd, "12345678"));
	TEST_EQ(BUF_SZ - 1, strlen(pd->psBuf));
)

int main(void)
{
	mul_dummy_printf("you shouldn't see me!\n");
	mul_dummy_ext_printf(0, "you shouldn't see me!\n");
	int n3 = 3;
	mul_ext_printf(0, "something printed via standard printf: %d, %d, %d\n",
			1, 2, n3);
	mul_ext_fprintf(stdout, "something printed via standard fprintf: "
			"%d, %d, %d\n", 1, 2, n3);

	char buf[BUF_SZ];
	mulExtSnprintfData_t pd = MUL_EXT_SNPRINT_DATA_INIT(buf, sizeof(buf));
	mul_ext_snprintf(&pd, "print to buf: %d", 1);
	mul_ext_snprintf(&pd, ", %d, %d", 2, n3);
	printf("mul_ext_snprintf() result: %s\n", buf);

	mul_ext_snp_data_reset(&pd);
	RUN_TEST_XF(t_snp, eMulUtContinueOnFail, &pd);

	TEST_DONE();
}
