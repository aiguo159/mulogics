/*
@file buf_output_unit.cpp

*/

#include <iostream>
#include <sstream>

#include "mul/base/sio/buf_hrf.hpp"
#include "mul/base/unit.h"

TEST_FN(buf_output, out0, eMulUtContinueOnFail, {
	const char *buf = "abcd12345XYZ789hHjJ";
	const char *out_exp =
			"61 62 63 64 31 32 33 34 35 58 59 5a 37 38 39 68 "
			"[abcd12345XYZ789h]\n"
			"48 6a 4a 00                                     [HjJ.]";
	std::stringstream ss;
	mul::sio::buf2ascii<mul::sio::out_null>(ss, buf, strlen(buf) + 1);
	TEST_STR_EQ(ss.str().c_str(), out_exp);

	std::cout << ss.str() << "\n";

	const char *out_exp2 =
			"0x000: 61 62 63 64 31 32 33 34 35 58 59 5a 37 38 39 68 "
			"[abcd12345XYZ789h]\n"
			"0x010: 48 6a 4a 00                                     [HjJ.]";
	ss.str("");
	mul::sio::buf2ascii<mul::sio::offset_only>(ss, buf, strlen(buf) + 1);
	TEST_STR_EQ(ss.str().c_str(), out_exp2);

	std::cout << ss.str() << "\n";

	ss.str("");
	mul::sio::buf2ascii<mul::sio::addr_only>(ss, buf, strlen(buf) + 1);
	ss << "\n";
	mul::sio::buf2ascii<mul::sio::offset_addr>(ss, buf, strlen(buf) + 1);
	std::cout << ss.str() << "\n";

	mul::sio::PrintBufFn_t *pf = mul::sio::buf2ascii<mul::sio::offset_addr>;
	ss.str("");
	pf(ss, buf, strlen(buf) + 1);
	std::cout << "last:\n" << ss.str() << "\n";

	ss.str("");
	ss << "\n";
	mul::sio::buf2hex_bytes<mul::sio::addr_only>(ss, buf, strlen(buf) + 1);
	ss << "\n";
	mul::sio::buf2hex_bytes<mul::sio::offset_addr>(ss, buf, strlen(buf) + 1);
	std::cout << ss.str() << "\n";
})
