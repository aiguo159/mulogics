#include "mul/base/obj/name.hpp"

#include <sstream>
#include <string>

#include "mul/base/unit.h"

using namespace mul;

namespace {

struct UnameImpl {
	std::string uname() const { return "uname"; }
	std::ostream &out2os(std::ostream &os) const
	{
		os << uname();
		return os;
	}
};

struct CnameImpl {
	const char *cname() const { return "cname"; }
};

struct NamedCstr : public CstrName {
	const char *cname() const override { return "named"; }
};

}  // namespace

static_assert(HasUname_c<UnameImpl>);
static_assert(HasUname_c<EmptyUname>);
static_assert(HasCname_c<CnameImpl>);
static_assert(HasCname_c<EmptyCname>);
static_assert(HasCname_c<DvEmptyCname>);

TEST_FN(Name, ops, eMulUtContinueOnFail, {
	EmptyCname ec;
	TEST_EQ(std::string{ec.cname()}, "");

	EmptyUname eu;
	TEST_EQ(std::string{eu.uname()}, "");
	std::ostringstream os;
	eu.out2os(os);
	TEST_TRUE(os.str().empty());

	DvEmptyCname dc;
	TEST_EQ(std::string{dc.cname()}, "");

	NamedCstr nc;
	TEST_EQ(std::string{nc.cname()}, "named");
})
