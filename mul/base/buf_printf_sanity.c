#include "mul/base/buf_printf.h"
#include "mul/base/ku_main.h"
#include "mul/base/printf_fn.h"
#include "mul/base/xio.h"

KU_MAIN({
	MUL_PRINTF("test: %s\n", "ok");

	const char buf[] = "test buf_printf";
	mul_buf_printf_fx_offset(0, mul_ext_printf, buf, 37);
	mul_buf_printf_fx_addr(  0, mul_ext_printf, buf, 37);
	mul_buf_printf(0, mul_ext_printf, mul_printf_fx_empty, buf, 37);
	mul_buf_printf(0, mul_ext_printf, mul_printf_fx_addr_offset,
			buf, 37);
	return 0;
})
