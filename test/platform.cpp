/**
@file platform.cpp

Test program to print platform info using the C++ API.
*/

#include "mul/base/xp/platform_output.hpp"

#include <iostream>

int main() {
	std::cout << "Platform Info (C++ API):\n";
	std::cout << "========================\n";
	std::cout << mul::Platform{} << "\n";
	return 0;
}
