/**
@file st_link_test.cpp

*/

#include <algorithm>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

int main()
{
	std::string s1 = "okok";
	std::string s2 = s1.append(" right");
	std::cout << s1 << s2 << "\n";

	std::vector<int> vn;
	vn.push_back(101);
	vn.push_back(92);
	vn.push_back(237);
	vn.push_back(280);
	std::copy(vn.begin(), vn.end(), std::ostream_iterator<int>(std::cout, " "));
	std::cout << "\n";

	return 0;
}
