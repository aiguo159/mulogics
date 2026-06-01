#include "mul/base/obj/idable.hpp"

#include <string>
#include <type_traits>

#include "mul/base/unit.h"

using namespace mul;

namespace {

struct UidImpl : public Uid<unsigned> {
	unsigned uid() const noexcept override { return 9; }
};

struct IdableImpl : public Idable<unsigned> {
	unsigned uid() const noexcept override { return 12; }
	const char *cls_name() const noexcept override { return "idable"; }
};

struct ValueUid {
	using uid_t = int;
	int uid() const noexcept { return 3; }
};

}  // namespace

static_assert(HasUid_c<UidImpl>);
static_assert(HasUid_c<IdableImpl>);
static_assert(HasUid_c<ValueUid>);
static_assert(!HasUid_c<std::string>);
static_assert(std::is_base_of_v<Uid<unsigned>, Idable<unsigned>>);

TEST_FN(Idable, ops, eMulUtContinueOnFail, {
	UidImpl uid;
	IdableImpl id;
	TEST_EQ(uid.uid(), 9u);
	TEST_EQ(id.uid(), 12u);
	TEST_EQ(std::string{id.cls_name()}, "idable");
})
