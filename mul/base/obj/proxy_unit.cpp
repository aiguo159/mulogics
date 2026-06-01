#include "mul/base/obj/proxy.hpp"

#include <memory>
#include <type_traits>

#include "mul/base/unit.h"

using namespace mul;

namespace {

struct Int {
	int v_;
	explicit Int(int v) : v_{v}
	{}
};

struct NonConstOnlyProxy {
	using element_type = Int;
	Int v_{1};

	Int *get() noexcept { return &v_; }
	Int *operator->() noexcept { return &v_; }
	Int &operator*() noexcept { return v_; }
};

}  // namespace

static_assert(ObjProxy_c<PrivateInst<Int>>);
static_assert(ObjProxy_c<RefWrap<Int>>);
static_assert(ObjProxy_c<PermPtrWrap<Int>>);
static_assert(ObjProxy_c<std::shared_ptr<Int>>);
static_assert(ObjProxy_c<std::unique_ptr<Int>>);
static_assert(ObjProxy_c<PrivInstProxy<Int>>);
static_assert(ObjProxy_c<RefProxy<Int>>);
static_assert(!ObjProxy_c<NonConstOnlyProxy>);
static_assert(std::is_base_of_v<ObjProxy<Int>, RefProxy<Int>>);
static_assert(!std::is_convertible_v<RefProxy<Int>*, RefWrap<Int>*>);

TEST_FN(ObjProxy, ops, eMulUtContinueOnFail, {
	PrivateInst<Int> pi{1};
	TEST_EQ(pi.get()->v_, 1);
	pi->v_ = 2;
	TEST_EQ((*pi).v_, 2);
	const auto &cpi = pi;
	TEST_EQ(cpi.get()->v_, 2);
	TEST_EQ(cpi->v_, 2);
	TEST_EQ((*cpi).v_, 2);

	Int i{3};
	RefWrap<Int> rw{i};
	rw->v_ = 4;
	TEST_EQ(i.v_, 4);
	const auto &crw = rw;
	TEST_EQ(crw.get()->v_, 4);
	TEST_EQ((*crw).v_, 4);

	PermPtrWrap<Int> pw{&i};
	pw->v_ = 5;
	TEST_EQ(i.v_, 5);
	const auto &cpw = pw;
	TEST_EQ(cpw.get()->v_, 5);
	TEST_EQ((*cpw).v_, 5);
})

TEST_FN(WrapProxy, ops, eMulUtContinueOnFail, {
	Int i{7};
	RefProxy<Int> rp{i};
	ObjProxy<Int> *bp = &rp;
	TEST_EQ(bp->get()->v_, 7);
	bp->get()->v_ = 8;
	TEST_EQ(i.v_, 8);
	TEST_EQ(bp->operator*().v_, 8);

	const auto &crp = rp;
	TEST_EQ(crp.get()->v_, 8);
	TEST_EQ(crp->v_, 8);
	TEST_EQ((*crp).v_, 8);
})
