// Simple test to verify Boost.ut is working
#include <boost/ut.hpp>

int main()
{
	using namespace boost::ut;

	"basic test"_test = [] {
		expect(1 == 1_i);
		expect(2_i == 2);
	};

	"string test"_test = [] {
		std::string s = "hello";
		expect(s == std::string{"hello"});
		expect(s.size() == 5_ul);
	};

	"arithmetic"_test = [] {
		expect(42_i == 42);
		expect(3.14_d > 3.0);
		expect(that % true);
	};

	return 0;
}
