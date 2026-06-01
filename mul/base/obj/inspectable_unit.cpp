#include "mul/base/obj/inspectable.hpp"

#include <sstream>
#include <type_traits>

#include "mul/base/unit.h"

using namespace mul;

namespace {

struct InspectableImpl : public Inspectable {
	std::ostream &inspect(std::ostream &os, const std::string &pfx = "") const
		override
	{
		os << pfx << "value";
		return os;
	}
};

}  // namespace

static_assert(Inspectable_c<InspectableImpl>);
static_assert(std::is_copy_constructible_v<InspectableImpl>);
static_assert(std::is_move_constructible_v<InspectableImpl>);

TEST_FN(Inspection, ops, eMulUtContinueOnFail, {
	InspectableImpl obj;
	std::ostringstream os;
	obj.inspect(os, "--");
	TEST_EQ(os.str(), "--value");

	std::ostringstream os2;
	obj.describe(os2);
	TEST_EQ(os2.str(), "inspectable object");

	std::ostringstream os3;
	InspectOutput{obj, "++"}.out2os(os3);
	TEST_EQ(os3.str(), "++value");

	auto oldIndent = Inspectable::indent();
	Inspectable::set_indent("\t");
	TEST_EQ(Inspectable::indent(), "\t");
	Inspectable::set_indent(oldIndent);
})
