/*
@file stopwatch.cpp

*/

#include "mul/base/stopwatch.hpp"

#include <condition_variable>
#include <iostream>

#include "mul/base/ku_main.h"

using namespace mul;

KU_MAIN({
	Stopwatch sw;
	for (int i = 0; i < 10000000; ++i) {}
	sw.stop();

	std::cout << "time-ns: " << sw.get_duration() << "\n";
	std::cout << "time-us: " << sw.get_duration<std::chrono::microseconds>()
			<< "\n";

	return 0;
})


