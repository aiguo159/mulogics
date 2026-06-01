/*
@file sync_os_unit.cpp

*/

#include <sstream>

#include "mul/base/unit.h"
#include "sync_os.hpp"

// Because of the way mutex lock is used in log_strm, clang's static analysis
// of can't handle it properly and generates warnings.
CLANG_DIAG_OFF_THREAD_SAFETY

namespace mul {
namespace log {

// This test follows how MLOG family of macros work; if the design of MLOG
// changes, SyncOs family of logger will need to change too and this test
// function.
#define VERIFY(LG_t)  {  \
	mul::LogAttr attr{__FILE__, __func__, __LINE__, 5};  \
	std::stringstream ss;  \
	LG_t<> lg_1(ss, "");  \
	LogStrm *lx = lg_1.log_strm(mul::log::mod_(), attr);  \
	(*lx)() << "something " << 101 << " more";  \
	lx->eol();  \
	const char buf_1[] = "something 101 more\n";  \
	TEST_STR_EQ(buf_1, ss.str().c_str());  \
\
	int nx = 101; int ny = -237;  \
	lx = lg_1.log_strm(mul::log::mod_(), attr);  \
	ss.str(""); lx->cfl<64>("something %d then %d", nx, ny); lx->eol();  \
	const char buf_2[] = "something 101 then -237\n";  \
	TEST_STR_EQ(buf_2, ss.str().c_str());  \
\
	/* Test std::format-based logging (.fmt()) */  \
	lx = lg_1.log_strm(mul::log::mod_(), attr);  \
	ss.str(""); lx->fmt("fmt: {} and {}", 42, "hello"); lx->eol();  \
	const char buf_3[] = "fmt: 42 and hello\n";  \
	TEST_STR_EQ(buf_3, ss.str().c_str());  \
\
	lx = lg_1.log_strm(mul::log::mod_(), attr);  \
	ss.str(""); lx->fmt("hex: {:#x}, float: {:.2f}", 255, 3.14); lx->eol();  \
	const char buf_4[] = "hex: 0xff, float: 3.14\n";  \
	TEST_STR_EQ(buf_4, ss.str().c_str());  \
\
	/* Test locale-aware std::format (.fmt() with locale) */  \
	lx = lg_1.log_strm(mul::log::mod_(), attr);  \
	ss.str(""); lx->fmt(std::locale::classic(), "locale: {:L}", 1234567); lx->eol();  \
	const char buf_5[] = "locale: 1234567\n";  \
	TEST_STR_EQ(buf_5, ss.str().c_str());  \
}


#define VERIFY2(LG_t)  {  \
	mul::LogAttr attr{__FILE__, __func__, __LINE__, 5};  \
	std::stringstream ss;  \
	LG_t<> lg_1("", mul::logtag::Empty(), std::ref(ss));  \
	LogStrm *lx = lg_1.log_strm(mul::log::mod_(), attr);  \
	(*lx)() << "something " << 101 << " more";  \
	lx->eol();  \
	const char buf_1[] = "something 101 more\n";  \
	TEST_STR_EQ(buf_1, ss.str().c_str());  \
\
	int nx = 101; int ny = -237;  \
	lx = lg_1.log_strm(mul::log::mod_(), attr);  \
	ss.str(""); lx->cfl<64>("something %d then %d", nx, ny); lx->eol();  \
	const char buf_2[] = "something 101 then -237\n";  \
	TEST_STR_EQ(buf_2, ss.str().c_str());  \
\
	/* Test std::format-based logging (.fmt()) */  \
	lx = lg_1.log_strm(mul::log::mod_(), attr);  \
	ss.str(""); lx->fmt("values: {} {}", nx, ny); lx->eol();  \
	const char buf_3[] = "values: 101 -237\n";  \
	TEST_STR_EQ(buf_3, ss.str().c_str());  \
\
	/* Test locale-aware std::format (.fmt() with locale) */  \
	lx = lg_1.log_strm(mul::log::mod_(), attr);  \
	ss.str(""); lx->fmt(std::locale::classic(), "num: {:L}", 9876543); lx->eol();  \
	const char buf_4[] = "num: 9876543\n";  \
	TEST_STR_EQ(buf_4, ss.str().c_str());  \
}

TEST_FN(log_to_stdos, output, eMulUtContinueOnFail, {
	VERIFY(SyncOs);
	VERIFY(SyncOsMx);
	VERIFY2(SyncOsBuf);
	VERIFY2(SyncOsBufMx);
})

}
}
