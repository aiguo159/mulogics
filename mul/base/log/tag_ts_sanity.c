/*
@file tag_ts_sanity.c

*/

#include <stdio.h>

#include "mul/base/log/tag_ts.h"

int main(void)
{
	mulLogAttr_t attr = {__FILE__, __func__, __LINE__, 5};

	char buf[128];
	printf("tag: %d: ", mul_logtag_ts_sh(
			(void*)g_mulTsFmt_dtime, MUL_LOG_MOD(), &attr, buf, 127));
	printf("%s\n", buf);
	printf("tag: %d: ", mul_logtag_ts_log(
			(void*)g_mulTsFmt_time, MUL_LOG_MOD(), &attr, buf, 127));
	printf("%s\n", buf);
	printf("tag: %d: ", mul_logtag_ts_dbg(
			(void*)g_mulTsFmt_ymd_hms, MUL_LOG_MOD(), &attr, buf, 127));
	printf("%s\n", buf);

	mulTsTagData_t td = {g_mulTsFmt_hms, "TEST#"};
	printf("tag: %d: ",
			mul_logtag_ts_pfx((void*)&td, MUL_LOG_MOD(), &attr, buf, 127));
	printf("%s\n", buf);
	return 0;
}
