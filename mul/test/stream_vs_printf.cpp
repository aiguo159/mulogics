/*
@file stream_vs_printf.cpp

*/

#include <cstring>
//#include <format>
#include <iostream>
#include <sstream>
#include <strstream>

#include <boost/iostreams/device/array.hpp>
#include <boost/iostreams/stream.hpp>
#include "mul/base/buf_printf.h"
#include "mul/base/printf_fn.h"
#include "mul/base/stopwatch.hpp"

class StrBuf {
	char *buf_;
	size_t sz_;
	size_t pos_{0};

public:
	StrBuf(char *buf, size_t sz) : buf_{buf}, sz_{sz}
	{}

	//template <typename T>
	/*friend StrBuf & operator << (StrBuf &, char);
	friend StrBuf & operator << (StrBuf &, char);*/

	inline StrBuf & operator << (char c) {
		if (pos_ < sz_) {
			buf_[pos_++] = c;
		}
		return *this;
	}

	/*StrBuf & operator << (int n) {
		if (pos_ < sz_) {
			buf_[pos_] = c;
		}
		return *this;
	}*/
};
/*
StrBuf & operator << (StrBuf &sb, char c)
{
	if (sb.pos_ < sb.sz_) {
		sb.buf_[sb.pos_] = c;
	}
	return sb;
}
*/

void fp_printf(int nLoops)
{
	float x = 3.14159;
	double y = 34893.8343;
	unsigned a = 45683;
	int b = 347384932;
	const char s[] = "abcdefg";

	{
		const char *pfTag = "using printf";
		mul::StopwatchPrint sp{std::cout, pfTag};
		for (int i = 0; i < nLoops; ++i) {
			char buf[256];
			snprintf(buf, sizeof(buf), "test-%d: %u %f %s %f %d\n", i, a, x, s, y, b);
		}
	}

	{
		const char *strmTag = "using sstream";
		mul::StopwatchPrint sp{std::cout, strmTag};
		for (int i = 0; i < nLoops; ++i) {
			std::ostringstream s2;
			s2 << "test-" << i << ' ' << a << ' ' << x << ' ' << s << ' ' << y << ' ' << b << "\n";
			//std::cout << s2.str();
		}
	}

	{
		// deprecated, compile may fail one day.
		const char *strmTag = "using old strstream";
		mul::StopwatchPrint sp{std::cout, strmTag};
		for (int i = 0; i < nLoops; ++i) {
			char buf[256];
			std::ostrstream s2{buf, sizeof(buf)};
			s2 << "test-" << i << ' ' << a << ' ' << x << ' ' << s << ' ' << y << ' ' << b << "\n";
			//std::cout << s2.str(); std::cout << buf;
		}
	}

	{
		const char strmTag[] = "using boost-stream";
		mul::StopwatchPrint sp{std::cout, strmTag};
		using namespace boost::iostreams;

		for (int i = 0; i < nLoops; ++i) {
			char buf[256];
			array_sink sink{buf};
			stream<array_sink> s2{sink};
			s2 << "test-" << i << ' ' << a << ' ' << x << ' ' << s << ' ' << y << ' ' << b << "\n";
			//s2.close();
		}
	}
}

int main(int argc, const char *argv[])
{
	//int n = 1000000000;
	int n = 10;
	if (argc > 1) {
		sscanf(argv[1], "%d", &n);
	}
	if (n < 1) {
		n = 1;
	}

	std::cout << "# of loops: " << n << "; time in nano-seconds:\n";
	fp_printf(n);

	return 0;
}
