/*
@file pthread_sanity_unit.cpp

*/

#include "mul/base/unit.h"

#include "mul/test/loop_adder.hpp"

TEST_FN(PthreadSanity, loops, eMulUtContinueOnFail, {
	using mul::Adder;
	Adder ax;
	std::thread th1{&Adder::busy_loop, &ax, 10000000};
	std::thread th2{&Adder::do_wait_loop, &ax, 10000, 10};

	th1.join();
	th2.join();
	TEST_EQ(ax.cnt_, 10000000 + 10000);
})
