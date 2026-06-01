#include "mul/base/_int/log2std.hpp"
#include "mul/base/log/ftrace.hpp"

void t_fn1(int nIn)
{
	MUL_TRPP_ENTER(mul::ftr::mod_(), () << "in: " << nIn);

	int NOEFFECT_VAR(nx) = nIn+103;

	++nx;
}

int t_fn2(void)
{
	MUL_TRPP_ENTER(mul::ftr::mod_(), () << "");

	MUL_TRPP_MSSG(mul::ftr::mod_(), () << "calling t_fn1");
	t_fn1(378);
	int nrtn = 1234;

	MUL_TRPP_ON_EXIT(mul::ftr::mod_(), << "return-" << nrtn);
	return nrtn;
}

int t_fn3(void)
{
	MUL_TRPP_ENTER( mul::ftr::mod_(), () << "" );

	MUL_TRPP_MSSG( mul::ftr::mod_(), () << "calling t_fn1" );
	t_fn1(569);

	MUL_TRPP_MSSG( mul::ftr::mod_(), () << "calling t_fn2" );
	t_fn2();

	int nrtn = 898;
	MUL_TRPP_ON_EXIT( mul::ftr::mod_(), << "return-" << nrtn );
	return nrtn;
}

#ifdef MUL_FTRACE_PP

using NameDepthFileLine = mul::logtag::Dual2<
		mul::ftr::TagNamesDepth_, mul::logtag::FileLine_>;
#endif

int main(void)
{
	MUL_TRPP_ONLY(
		mul::ftr::mod_()->set_lvl((mulLogLvl_t)100, (mulLogLvl_t)0);
		auto l2a = std::make_shared<
				mul::log::SyncOs<mul::ftr::TagNamesDepth_>>(
						std::cout, ": ");
		mul::ftr::mod_()->set_aon_logger(l2a);
	);

	t_fn1(5);
	t_fn3();

	MUL_TRPP_ONLY(
		auto l2b = std::make_shared<
				mul::log::SyncOs<mul::ftr::IndentedTag<
						mul::ftr::TagFnNameDepth_>>>(std::cout, ": ");
		mul::ftr::mod_()->set_aon_logger(l2b);
	);
	printf( "\nwith single-space indentation:\n" );
	t_fn1(5);
	t_fn3();

	MUL_TRPP_ONLY(
		auto l2c = std::make_shared<
				mul::log::SyncOs<mul::ftr::IndentFnNameDepth>>(std::cout, ": ");
		mul::ftr::mod_()->set_aon_logger(l2c);
	);
	printf( "\nwith double-space indentation:\n" );
	t_fn1(8);
	t_fn3();

	MUL_TRPP_ONLY(
		auto l2d = std::make_shared<
				mul::log::SyncOs<mul::ftr::IndentedTag<NameDepthFileLine>>>(
						std::cout, ": ", std::make_tuple(), std::make_tuple());
		mul::ftr::mod_()->set_aon_logger(l2d);
	);
	printf( "\nwith double-space indentation + file & line#:\n" );
	t_fn1(8);
	t_fn3();
	return 0;
}
