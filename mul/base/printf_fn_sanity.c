#include <stdio.h>
#include <string.h>

#include "printf_fn.h"

#define BUF_SZ 128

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
	printf("mul_ext_snprintf() result: %d/%zu: '%s'\n",
			pd.nLastPos, strlen(buf), buf);

	mul_ext_snp_data_reset(&pd);

	return 0;
}
