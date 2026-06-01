/*
@file tag_ts_sanity.cpp

*/

#include "mul/base/log/tag_ts.hpp"

#include <iostream>
#include <string_view>

#include "mul/base/kpp_main.h"

struct TagNameLvl {
	std::ostream &output_tag(std::ostream &os,
			const mul::LogModule *pLogMod, const mul::LogAttr &attr) const
	{
		os << pLogMod->name() << ':' << attr.nLvl_;
		return os;
	}
};


KPP_MAIN({
	mul::LogAttr attr{__FILE__, __func__, __LINE__, 5};

	mul::logtag::FmtTs t1(mul::logtag::tsfmt::DTIME);
	t1.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	mul::logtag::FmtTs t2(mul::logtag::tsfmt::TIME);
	t2.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	mul::logtag::FmtTs t3(mul::logtag::tsfmt::YMD_HMS);
	t3.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	mul::logtag::FmtTs t4(mul::logtag::tsfmt::HMS);
	t4.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	mul::logtag::FmtTs2<TagNameLvl> t5(mul::logtag::tsfmt::YMD_HMS);
	t5.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	mul::logtag::EpochTs t6;
	t6.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	mul::logtag::EpochTs2<TagNameLvl> t7;
	t7.output_tag(std::cout, mul::log::mod_(), attr) << "\n";

	return 0;
})
