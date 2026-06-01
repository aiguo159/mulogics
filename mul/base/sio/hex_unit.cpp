/*
@file hex_unit.cpp

*/

#include <iostream>
#include <sstream>

#include "mul/base/sio/hex.hpp"
#include "mul/base/unit.h"

static std::ostream& hex7_plus(std::ostream& os)
{
	return mul::sio::hex<7, '+'>(os);
}

TEST_FN(sio_hex, output, eMulUtContinueOnFail, {
	char buf[3];
	buf[0] = 0;
	buf[1] = 0;
	buf[2] = 0;
	mul::sio::put_l4b_x(buf, 0);
	TEST_EQ('0', buf[0]);
	mul::sio::put_l4b_x(buf, 9);
	TEST_EQ('9', buf[0]);
	mul::sio::put_l4b_x(buf, 10);
	TEST_EQ('a', buf[0]);
	mul::sio::put_l4b_x(buf, 15);
	TEST_EQ('f', buf[0]);

	mul::sio::put_c_02x(buf, 0xaf);
	buf[2] = 0;
	TEST_STR_EQ(buf, "af");
	mul::sio::put_c_02x(buf, 0x04);
	buf[2] = 0;
	TEST_STR_EQ(buf, "04");

	{
		std::stringstream s1;
		s1 << mul::sio::hex<> << 12345 << ", " << 56789;
		const char *out_exp = "3039, ddd5";
		TEST_STR_EQ(s1.str().c_str(), out_exp);

		std::stringstream s2;
		s2 << mul::sio::hex<6> << 12345 << ", " << hex7_plus << 56789;
		const char *exp2 = "003039, +++ddd5";
		TEST_STR_EQ(s2.str().c_str(), exp2);
		std::cout << s2.str() << "\n";
	}
	std::stringstream s3;
	s3 << mul::sio::Hex1(56789, 6) << ", " << 12345;
	const char *exp3 = "0x00ddd5, 12345";
	TEST_STR_EQ(s3.str().c_str(), exp3);
	std::cout << s3.str() << "\n";

	std::stringstream ss;
	{
		mul::sio::ScHex hx(ss, 6);
		hx(12345) << ", " << hx(56789, 5);
	}
	// Should be back to decimal output.
	ss << ", " << 34567;

	const char *out_exp = "0x003039, 0x0ddd5, 34567";
	TEST_STR_EQ(ss.str().c_str(), out_exp);

	std::cout << ss.str() << "\n";

	ss.str("");
	ss.clear();
	ss.fill('*');
	ss << mul::sio::Hex1<unsigned int>(0xab, 4)
			<< ", " << 42 << ", " << std::setw(4) << 7;
	TEST_STR_EQ(ss.str().c_str(), "0x00ab, 42, ***7");

	ss.str("");
	ss.clear();
	ss << mul::sio::Hex1<unsigned int>(0xddd5);
	TEST_STR_EQ(ss.str().c_str(), "0x0000ddd5");

	ss.str("");
	ss.clear();
	ss.fill('*');
	mul::sio::Hex hx(6, '+');
	ss << hx.start() << hx(12345) << ", " << hx(56789, 5)
			<< hx.end() << ", " << 42 << ", " << std::setw(4) << 7;
	TEST_STR_EQ(ss.str().c_str(), "0x++3039, 0x+ddd5, 42, ***7");
})
