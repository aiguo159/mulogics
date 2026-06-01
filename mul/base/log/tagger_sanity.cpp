/*
@file tagger_sanity.cpp

*/

#include "mul/base/log/tagger.hpp"

#include <iostream>

#include "mul/base/kpp_main.h"

KPP_MAIN({
	mul::LogAttr attr{__FILE__, __func__, __LINE__, 5};

	mul::logtag::NameLvl t1;
	t1.output_tag(std::cout, mul::log::mod_(), attr) << "\n";
	std::cout << t1(mul::log::mod_(), attr) << "\n";

	mul::logtag::LogNameLvl t2;
	t2.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	mul::logtag::FileLine t4;
	t4.output_tag(std::cout, mul::log::mod_(), attr)
			<< "\n";
	std::cout << t4(mul::log::mod_(), attr) << "\n";

	mul::logtag::ModLvlFileLine t5;
	t5.output_tag(std::cout, mul::log::mod_(), attr) << "\n";
	std::cout << t5(mul::log::mod_(), attr) << "\n";

	mul::logtag::DbgNameLvl t3;
	t3.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	static const char hy = '-';

	mul::logtag::FileLine<char, hy> t7x;
	t7x.output_tag(std::cout, mul::log::mod_(), attr) << "\n";
/*
#if __cplusplus >= 202002L
	mul::logtag::NameSepLvl<std::string_view, std::string_view(hy)> t7y{};
	t7y.output_tag(std::cout, mul::log::app_mod(), attr) << "\n";
#endif
*/
	mul::logtag::PfxNameLvl<char, '#'> t8{"LOG#"};
	t8.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	mul::logtag::NameLvlPost<> t9("@ ");
	t9.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	mul::logtag::NameLvlPost<char, hy> t9x{"@ "};
	t9x.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	mul::logtag::P2NameLvl<> t10("TEST:", "# ");
	t10.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	mul::logtag::Dual<mul::logtag::LogNameLvl<>, mul::logtag::P2NameLvl<>>
		dt1{std::make_tuple(), std::make_tuple(":T2:", "# ")};
	dt1.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	return 0;
})
