/*
@file ss_buf_unit.cpp

Unit tests for ss_buf.hpp: LogStringBuf, SsBufLogStrm, and SsBufLogger.
*/

#include <sstream>

#include "mul/base/unit.h"
#include "ss_buf.hpp"
#include "sync_os.hpp"

CLANG_DIAG_OFF_THREAD_SAFETY

namespace mul {
namespace log {

// -- LogStringBuf tests ------------------------------------------------------

TEST_FN(log_string_buf, basic, eMulUtContinueOnFail, {
	LogStringBuf sbuf;
	std::ostream os(&sbuf);
	os << "hello world";
	std::string s = sbuf.take();
	TEST_STR_EQ("hello world", s.c_str());
})

TEST_FN(log_string_buf, empty_take, eMulUtContinueOnFail, {
	LogStringBuf sbuf;
	std::string s = sbuf.take();
	TEST_EQ(std::size_t(0), s.size());
})

TEST_FN(log_string_buf, reuse, eMulUtContinueOnFail, {
	LogStringBuf sbuf;
	std::ostream os(&sbuf);

	os << "first";
	std::string s1 = sbuf.take();
	TEST_STR_EQ("first", s1.c_str());

	os << "second";
	std::string s2 = sbuf.take();
	TEST_STR_EQ("second", s2.c_str());

	os << "third";
	std::string s3 = sbuf.take();
	TEST_STR_EQ("third", s3.c_str());
})

TEST_FN(log_string_buf, mixed_types, eMulUtContinueOnFail, {
	LogStringBuf sbuf;
	std::ostream os(&sbuf);
	os << "n=" << 42 << " pi=" << 3.14 << " c=" << 'X';
	std::string s = sbuf.take();
	TEST_STR_EQ("n=42 pi=3.14 c=X", s.c_str());
})

TEST_FN(log_string_buf, overflow_bulk, eMulUtContinueOnFail, {
	// Write > 256 bytes in one xsputn to trigger the slow path.
	std::string big(400, 'A');
	LogStringBuf sbuf;
	std::ostream os(&sbuf);
	os << big;
	std::string s = sbuf.take();
	TEST_EQ(std::size_t(400), s.size());
	TEST_STR_EQ(big.c_str(), s.c_str());
})

TEST_FN(log_string_buf, overflow_incremental, eMulUtContinueOnFail, {
	// Write many small chunks to exceed 256 bytes via repeated xsputn.
	LogStringBuf sbuf;
	std::ostream os(&sbuf);
	std::string expected;
	for (int i = 0; i < 100; ++i) {
		os << "item" << i << " ";
		expected += "item" + std::to_string(i) + " ";
	}
	std::string s = sbuf.take();
	TEST_STR_EQ(expected.c_str(), s.c_str());
})

TEST_FN(log_string_buf, overflow_single_char, eMulUtContinueOnFail, {
	// Fill exactly 256 bytes, then one more to trigger overflow(ch).
	LogStringBuf sbuf;
	std::ostream os(&sbuf);
	std::string fill(256, 'B');
	os << fill;
	os.put('Z');  // triggers overflow
	std::string s = sbuf.take();
	TEST_EQ(std::size_t(257), s.size());
	TEST_EQ('Z', s[256]);
	TEST_STR_EQ((fill + "Z").c_str(), s.c_str());
})

TEST_FN(log_string_buf, reset, eMulUtContinueOnFail, {
	LogStringBuf sbuf;
	std::ostream os(&sbuf);
	os << "discard this";
	sbuf.reset();
	os << "keep this";
	std::string s = sbuf.take();
	TEST_STR_EQ("keep this", s.c_str());
})

TEST_FN(log_string_buf, reuse_after_overflow, eMulUtContinueOnFail, {
	// Verify take() resets correctly even after buffer growth.
	LogStringBuf sbuf;
	std::ostream os(&sbuf);
	std::string big(500, 'C');
	os << big;
	std::string s1 = sbuf.take();
	TEST_EQ(std::size_t(500), s1.size());

	os << "small";
	std::string s2 = sbuf.take();
	TEST_STR_EQ("small", s2.c_str());
})

// -- SsBufLogger cache tests -------------------------------------------------

// Minimal writer that captures messages.
struct StrCapture {
	std::vector<std::string> messages;
	void write(const LogAttr &, std::string &&s) {
		messages.push_back(std::move(s));
	}
	void flush() {}
};

TEST_FN(ss_buf_logger, basic_flow, eMulUtContinueOnFail, {
	LogAttr attr{__FILE__, __func__, __LINE__, 5};
	SsBufLogger<StrCapture> lg("", logtag::Empty());
	auto *lx = lg.log_strm(mod_(), attr);
	(*lx)() << "hello " << 42;
	lx->eol();
	TEST_EQ(std::size_t(1), lg.messages.size());
	TEST_STR_EQ("hello 42\n", lg.messages[0].c_str());
})

TEST_FN(ss_buf_logger, cache_reuse, eMulUtContinueOnFail, {
	LogAttr attr{__FILE__, __func__, __LINE__, 5};
	SsBufLogger<StrCapture> lg("", logtag::Empty());

	auto *lx1 = lg.log_strm(mod_(), attr);
	(*lx1)() << "msg1";
	lx1->eol();

	auto *lx2 = lg.log_strm(mod_(), attr);
	(*lx2)() << "msg2";
	lx2->eol();

	// Same cached object should be reused.
	TEST_EQ(lx1, lx2);

	TEST_EQ(std::size_t(2), lg.messages.size());
	TEST_STR_EQ("msg1\n", lg.messages[0].c_str());
	TEST_STR_EQ("msg2\n", lg.messages[1].c_str());
})

TEST_FN(ss_buf_logger, multiple_messages, eMulUtContinueOnFail, {
	LogAttr attr{__FILE__, __func__, __LINE__, 5};
	SsBufLogger<StrCapture> lg(": ", logtag::Empty());
	for (int i = 0; i < 10; ++i) {
		auto *lx = lg.log_strm(mod_(), attr);
		(*lx)() << "msg " << i;
		lx->eol();
	}
	TEST_EQ(std::size_t(10), lg.messages.size());
	TEST_STR_EQ(": msg 0\n", lg.messages[0].c_str());
	TEST_STR_EQ(": msg 9\n", lg.messages[9].c_str());
})

// -- Nested invocation test --------------------------------------------------

// Writer that triggers a nested log call on its first write.
struct NestingCapture {
	std::vector<std::string> messages;
	Logger *logger_ptr = nullptr;
	bool nest_next = false;

	void write(const LogAttr &attr, std::string &&s) {
		messages.push_back(std::move(s));
		if (nest_next) {
			nest_next = false;
			auto *lx = logger_ptr->log_strm(mod_(), attr);
			(*lx)() << "inner";
			lx->eol();
		}
	}
	void flush() {}
};

TEST_FN(ss_buf_logger, nested_invocation, eMulUtContinueOnFail, {
	LogAttr attr{__FILE__, __func__, __LINE__, 5};
	SsBufLogger<NestingCapture> lg("", logtag::Empty());
	lg.logger_ptr = &lg;
	lg.nest_next = true;

	auto *lx = lg.log_strm(mod_(), attr);
	(*lx)() << "outer";
	lx->eol();

	// Outer write fires first, then nested write.
	TEST_EQ(std::size_t(2), lg.messages.size());
	TEST_STR_EQ("outer\n", lg.messages[0].c_str());
	TEST_STR_EQ("inner\n", lg.messages[1].c_str());
})

// -- Integration with SyncOsBuf (end-to-end via Str2Os) ----------------------

TEST_FN(ss_buf_logger, via_sync_os_buf, eMulUtContinueOnFail, {
	LogAttr attr{__FILE__, __func__, __LINE__, 5};
	std::stringstream ss;
	SyncOsBuf<> lg("", logtag::Empty(), std::ref(ss));

	auto *lx = lg.log_strm(mod_(), attr);
	(*lx)() << "buffered " << 99;
	lx->eol();
	TEST_STR_EQ("buffered 99\n", ss.str().c_str());

	ss.str("");
	lx = lg.log_strm(mod_(), attr);
	lx->cfl<64>("cfl %d %s", 7, "ok");
	lx->eol();
	TEST_STR_EQ("cfl 7 ok\n", ss.str().c_str());

	ss.str("");
	lx = lg.log_strm(mod_(), attr);
	lx->fmt("fmt {} {}", 3, "go");
	lx->eol();
	TEST_STR_EQ("fmt 3 go\n", ss.str().c_str());
})

}  // namespace log
}  // namespace mul
