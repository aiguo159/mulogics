/*
@file tag_fn_unit.c

*/

#include "mul/base/unit.h"
#include "mul/base/log/tag_fn.h"

#include <string.h>

TEST_FN(log_tag_fn, gen1, eMulUtContinueOnFail, {
	char buf[128];

	mulLogAttr_t logAttr = {"file", "test", 101, 5};

	mul_logtag_name_lvl(NULL, MUL_LOG_MOD(), &logAttr, buf, sizeof(buf));
	TEST_STR_EQ("APP:5", buf);

	mul_logtag_log_name_lvl(NULL, MUL_LOG_MOD(), &logAttr, buf, sizeof(buf));
	TEST_STR_EQ("LOG:APP:5", buf);

	mul_logtag_dbg_name_lvl(NULL, MUL_LOG_MOD(), &logAttr, buf, sizeof(buf));
	TEST_STR_EQ("DBG:APP:5", buf);

	mul_logtag_file_line(NULL, MUL_LOG_MOD(), &logAttr, buf, sizeof(buf));
	TEST_STR_EQ("file#101", buf);

	mul_logtag_fn_file_line(NULL, MUL_LOG_MOD(), &logAttr, buf, sizeof(buf));
	TEST_STR_EQ("test@file#101", buf);

	mul_logtag_full(NULL, MUL_LOG_MOD(), &logAttr, buf, sizeof(buf));
	TEST_STR_EQ("APP:5:test@file#101", buf);

	mul_logtag_name_file_line(NULL, MUL_LOG_MOD(), &logAttr, buf, sizeof(buf));
	TEST_STR_EQ("APP:5:file#101", buf);
})

// Helper tag function that copies a string from context.
static int _copy_str_tag(void *pCxt, mulLogModule_t *pLogMod,
		const mulLogAttr_t *pAttr, char *pTagBuf, int nBufSz)
{
	(void)pLogMod; (void)pAttr;
	const char *s = (const char*)pCxt;
	int n = snprintf(pTagBuf, nBufSz, "%s", s);
	return (n >= nBufSz) ? nBufSz - 1 : n;
}

TEST_FN(log_tag_fn, dual_p1, eMulUtContinueOnFail, {
	char buf[64];
	mulLogAttr_t logAttr = {"file", "fn", 10, 3};

	mulLogDualTag_t dual = {
		.psSeparator = "::",
		.nSepLen = 2,
		.pTagCxt_1 = (void*)"TAG1",
		.tag_fn_1 = _copy_str_tag,
		.pTagCxt_2 = (void*)"TAG2",
		.tag_fn_2 = _copy_str_tag
	};

	// Normal case: plenty of buffer space.
	memset(buf, 0, sizeof(buf));
	int n = mul_logtag_dual_p1(&dual, MUL_LOG_MOD(), &logAttr, buf, sizeof(buf));
	TEST_STR_EQ("TAG1::TAG2", buf);
	TEST_EQ(10, n);

	// With different separator.
	dual.psSeparator = "-";
	dual.nSepLen = 1;
	memset(buf, 0, sizeof(buf));
	n = mul_logtag_dual_p1(&dual, MUL_LOG_MOD(), &logAttr, buf, sizeof(buf));
	TEST_STR_EQ("TAG1-TAG2", buf);
	TEST_EQ(9, n);

	// Tight buffer: tag2 should be truncated (tag1 has priority).
	dual.psSeparator = "::";
	dual.nSepLen = 2;
	dual.pTagCxt_1 = (void*)"FIRST";
	dual.pTagCxt_2 = (void*)"SECOND";
	memset(buf, 0, sizeof(buf));
	// Buffer size 10: "FIRST" (5) + "::" (2) + "SEC" (3, truncated) = 10
	n = mul_logtag_dual_p1(&dual, MUL_LOG_MOD(), &logAttr, buf, 11);
	TEST_STR_EQ("FIRST::SEC", buf);
	TEST_EQ(10, n);

	// Very tight: only tag1 fits.
	memset(buf, 0, sizeof(buf));
	n = mul_logtag_dual_p1(&dual, MUL_LOG_MOD(), &logAttr, buf, 8);
	TEST_EQ(7, n);  // "FIRST::" truncated
})

TEST_FN(log_tag_fn, dual_p2, eMulUtContinueOnFail, {
	char buf[64];
	mulLogAttr_t logAttr = {"file", "fn", 10, 3};

	mulLogDualTag_t dual = {
		.psSeparator = "::",
		.nSepLen = 2,
		.pTagCxt_1 = (void*)"TAG1",
		.tag_fn_1 = _copy_str_tag,
		.pTagCxt_2 = (void*)"TAG2",
		.tag_fn_2 = _copy_str_tag
	};

	// Normal case: plenty of buffer space.
	// Output order is still tag1 + sep + tag2.
	memset(buf, 0, sizeof(buf));
	int n = mul_logtag_dual_p2(&dual, MUL_LOG_MOD(), &logAttr, buf, sizeof(buf));
	TEST_STR_EQ("TAG1::TAG2", buf);
	TEST_EQ(10, n);

	// With different separator.
	dual.psSeparator = "-";
	dual.nSepLen = 1;
	memset(buf, 0, sizeof(buf));
	n = mul_logtag_dual_p2(&dual, MUL_LOG_MOD(), &logAttr, buf, sizeof(buf));
	TEST_STR_EQ("TAG1-TAG2", buf);
	TEST_EQ(9, n);

	// Tight buffer: tag1 should be truncated (tag2 has priority).
	dual.psSeparator = "::";
	dual.nSepLen = 2;
	dual.pTagCxt_1 = (void*)"FIRST";
	dual.pTagCxt_2 = (void*)"SECOND";
	memset(buf, 0, sizeof(buf));
	// Buffer size 11: "FI" (2, truncated) + "::" (2) + "SECOND" (6) = 10
	n = mul_logtag_dual_p2(&dual, MUL_LOG_MOD(), &logAttr, buf, 11);
	TEST_STR_EQ("FI::SECOND", buf);
	TEST_EQ(10, n);

	// Exact fit for tag2 + separator, no room for tag1.
	memset(buf, 0, sizeof(buf));
	// Buffer size 9: "::" (2) + "SECOND" (6) + '\0' = 9, no room for tag1
	n = mul_logtag_dual_p2(&dual, MUL_LOG_MOD(), &logAttr, buf, 9);
	// When no space for tag1, just returns tag2 as-is.
	TEST_STR_EQ("SECOND", buf);
	TEST_EQ(6, n);

	// Longer tag1 gets truncated more.
	dual.pTagCxt_1 = (void*)"VERYLONGTAG1";
	dual.pTagCxt_2 = (void*)"T2";
	memset(buf, 0, sizeof(buf));
	// Buffer size 10: tag1 space = 10 - 2(sep) - 2(tag2) - 1 = 5
	n = mul_logtag_dual_p2(&dual, MUL_LOG_MOD(), &logAttr, buf, 10);
	TEST_STR_EQ("VERYL::T2", buf);
	TEST_EQ(9, n);
})
