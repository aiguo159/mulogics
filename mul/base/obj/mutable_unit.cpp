#include "mul/base/obj/mutable.hpp"

#include <memory>
#include <string>
#include <string_view>

#include "mul/base/unit.h"

using namespace mul;

namespace {

struct MutableViaStrImpl : public MutableViaStr {
	std::string last_;

	bool update(const std::string_view &sIn, std::string &sErr) override
	{
		last_ = sIn;
		sErr.clear();
		return true;
	}
};

struct UpgradeRec {
	int val_;
	bool upgraded_{false};

	explicit UpgradeRec(int v) : val_{v}
	{}

	void upgrade_from(UpgradeRec *old)
	{
		val_ = old->val_ + 1;
		upgraded_ = true;
	}
};

struct SelfUpgradeFrom {
	void upgrade_from(SelfUpgradeFrom*) {}
};

}  // namespace

static_assert(MutableViaStr_c<MutableViaStrImpl>);
static_assert(HasUpgradeFromFn_c<SelfUpgradeFrom>);
static_assert(has_upgrade_from_fn_v<SelfUpgradeFrom>);
static_assert(!HasUpgradeFromFn_c<int>);
static_assert(!has_upgrade_from_fn_v<DummyUpgradeFrom<int>>);

TEST_FN(MutableViaStr, concept, eMulUtContinueOnFail, {
	MutableViaStrImpl obj;
	std::string err = "x";
	TEST_TRUE(obj.update("abc", err));
	TEST_EQ(obj.last_, "abc");
	TEST_TRUE(err.empty());
})

TEST_FN(RtMutable, ops, eMulUtContinueOnFail, {
	auto p1 = std::make_shared<int>(1);
	RtMutable<int> x{p1};
	const auto &cx = x;
	TEST_EQ(*cx.get(), 1);

	auto p2 = std::make_shared<int>(2);
	x.replace(p2);
	TEST_EQ(*cx.get(), 2);

	auto up1 = std::make_shared<UpgradeRec>(10);
	RtMutable<UpgradeRec> ux{up1};
	TEST_EQ(ux.get()->val_, 10);

	auto up2 = std::make_shared<UpgradeRec>(20);
	ux.replace(up2);
	TEST_EQ(ux.get()->val_, 11);
	TEST_EQ(ux.get()->upgraded_, true);
})
