/*
@file ternary_unit.cpp

*/

#include "mul/base/ternary.hpp"

#include <cstdint>
#include <iostream>
#include <memory>
#include <sstream>
#include <string_view>
#include <type_traits>

#include "mul/base/log/sync_os.hpp"
#include "mul/base/log/tagger.hpp"
#include "mul/base/sugar.hpp"
#include "mul/base/unit.h"

using namespace mul;

namespace {

struct TrackedVal {
	inline static int liveCnt_ = 0;
	int v_ = 0;

	TrackedVal() : v_(0) {
		++liveCnt_;
	}

	explicit TrackedVal(int v) : v_(v) {
		++liveCnt_;
	}

	TrackedVal(const TrackedVal &rhs) : v_(rhs.v_) {
		++liveCnt_;
	}

	TrackedVal(TrackedVal &&rhs) noexcept : v_(rhs.v_) {
		++liveCnt_;
	}

	TrackedVal &operator=(const TrackedVal &) = default;
	TrackedVal &operator=(TrackedVal &&) = default;

	~TrackedVal() {
		--liveCnt_;
	}
};

struct MoveOnlyVal {
	int v_ = 0;

	explicit MoveOnlyVal(int v) : v_(v)
	{}

	MoveOnlyVal(const MoveOnlyVal &) = delete;
	MoveOnlyVal &operator=(const MoveOnlyVal &) = delete;

	MoveOnlyVal(MoveOnlyVal &&rhs) noexcept : v_(rhs.v_) {
		rhs.v_ = -1;
	}

	MoveOnlyVal &operator=(MoveOnlyVal &&rhs) noexcept {
		v_ = rhs.v_;
		rhs.v_ = -1;
		return *this;
	}
};

struct NonStreamableVal {
	int v_ = 0;

	explicit NonStreamableVal(int v) : v_(v)
	{}
};

struct alignas(64) OverAlignedVal {
	int v_ = 0;

	explicit OverAlignedVal(int v) : v_(v)
	{}
};

struct ThrowingAllocState {
	int allocCnt_ = 0;
	int throwOn_ = -1;
};

template<typename T>
struct ThrowingAlloc {
	using value_type = T;

	std::shared_ptr<ThrowingAllocState> state_;

	ThrowingAlloc() : state_{std::make_shared<ThrowingAllocState>()}
	{}

	explicit ThrowingAlloc(std::shared_ptr<ThrowingAllocState> state)
		: state_{std::move(state)}
	{}

	template<typename U>
	ThrowingAlloc(const ThrowingAlloc<U> &rhs) : state_{rhs.state_}
	{}

	[[nodiscard]] T *allocate(std::size_t n) {
		++state_->allocCnt_;
		if (state_->allocCnt_ == state_->throwOn_) {
			throw std::bad_alloc{};
		}
		return std::allocator<T>{}.allocate(n);
	}

	void deallocate(T *p, std::size_t n) noexcept {
		std::allocator<T>{}.deallocate(p, n);
	}

	template<typename U> struct rebind {
		using other = ThrowingAlloc<U>;
	};
};

bool is_aligned(const void *p, std::size_t align) {
	return (reinterpret_cast<std::uintptr_t>(p) % align) == 0;
}

}  // namespace

TEST_SETUP(ternary) {
	//auto *l2std = new mul::log::SyncOs<mul::logtag::FileLine<>>{std::cout, ": "};

	typedef mul::log::SyncOs<mul::logtag::FileLine<>> PrntLogger_t;
	std::shared_ptr<PrntLogger_t> l2std =
			std::make_shared<PrntLogger_t>(std::cout, ": ");
	log::_mod()->set_lvl(eLogLvlDbg, eLogLvlLowest);
	log::_mod()->set_logger(l2std, l2std);

	MLOG_(eLogLvlInfo, () << "mul log " << "ok ");
}

TEST_FN(ternary, base, eMulUtContinueOnFail, {
	TernaryTree<int> tr;
	bool isNew;
	TernaryTree<int>::KeyNode_t *nx =
			tr.insert(KNtsCharInputRng("abc"), &isNew, true, 237);
	TEST_TRUE(nx != nullptr);

	nx = tr.insert(KNtsCharInputRng("abd"), &isNew, true, 280);
	TEST_TRUE(nx != nullptr);
	TEST_EQ(280, nx->data_);

	nx = tr.insert(KNtsCharInputRng("xyz"), &isNew, true, 110);
	TEST_TRUE(nx != nullptr);
	TEST_EQ(110, nx->data_);

	std::cout << "sz: " << sizeof(TernaryTree<int>) << ": " << tr;

	tr.print_all_pre(std::cout, true);

	std::cout << "\nkeys:\n";
	tr.print_key_pre(std::cout, true);

	std::ostringstream customOs;
	auto dataOut = [](auto &os, const int &data) -> auto& {
		return os << "data(" << data << ")";
	};
	tr.print_key_pre(customOs, dataOut);
	TEST_TRUE(customOs.str().find("data(237)") != std::string::npos);
	TEST_TRUE(customOs.str().find("data(280)") != std::string::npos);
	TEST_TRUE(customOs.str().find("data(110)") != std::string::npos);

	std::ostringstream customAllOs;
	tr.print_all_pre(customAllOs, true, dataOut);
	TEST_TRUE(customAllOs.str().find("data(237)") != std::string::npos);

	TernaryTree<NonStreamableVal> noStreamTr;
	TEST_TRUE(noStreamTr.insert(KNtsCharInputRng("ns"), nullptr, false,
			NonStreamableVal{7}) != nullptr);
	std::ostringstream noStreamOs;
	noStreamTr.print_key_pre(noStreamOs, true,
			ObjOutNoop<std::ostringstream>{});
	TEST_TRUE(noStreamOs.str().find(" : ") != std::string::npos);

	TernaryTree<int>::InNode_t *pn;
	TernaryTree<int>::KeyNode_t *pk =
			tr.search(KNtsCharInputRng("abd"), &pn);
	TEST_TRUE(pk != nullptr);
	TEST_TRUE(pn == pk);
	TEST_EQ(280, pk->data_);

	TEST_EQ(nullptr, tr.search(KNtsCharInputRng("abu"), &pn));
	TEST_TRUE(pn == nullptr);
	TEST_EQ(nullptr, tr.search(KNtsCharInputRng("des"), &pn));
	TEST_TRUE(pn == nullptr);

	pk = tr.search(KNtsCharInputRng("xyzu"), &pn);
	TEST_TRUE(pk != nullptr);
	TEST_TRUE(pn == nullptr);
	TEST_EQ(110, pk->data_);

	pk = tr.search(KNtsCharInputRng("abc"), &pn);
	TEST_TRUE(pk != nullptr);
	TEST_EQ(pk, pn);

	TernaryTree<int>::KeyNode_t *pk2 =
			tr.search(KNtsCharInputRng("abcd"), &pn);
	TEST_TRUE(pk2 != nullptr);
	TEST_EQ(pk, pk2);
	TEST_EQ(nullptr, pn);

	pk = tr.search(KNtsCharInputRng("ab"), &pn);
	TEST_EQ(nullptr, pk);
	TEST_TRUE(pn != nullptr);

	pk = tr.find(KNtsCharInputRng("xyz"));
	TEST_EQ(nx, pk);

	pk = tr.find(KNtsCharInputRng("xy"));
	TEST_EQ(nullptr, pk);

	pk = tr.find(KNtsCharInputRng("xyzg"));
	TEST_EQ(nullptr, pk);

})

TEST_FN(ternary, replace_isNew_emptyKey, eMulUtContinueOnFail, {
	TernaryTree<int> tr;
	bool isNew = false;

	auto *n1 = tr.insert(std::string_view{"abc"}, &isNew, false, 10);
	TEST_TRUE(n1 != nullptr);
	TEST_TRUE(isNew);
	TEST_EQ(10, n1->data_);

	auto *n2 = tr.insert(std::string_view{"abc"}, &isNew, false, 20);
	TEST_TRUE(n2 != nullptr);
	TEST_FALSE(isNew);
	TEST_EQ(10, n2->data_);

	auto *n3 = tr.insert(std::string_view{"abc"}, &isNew, true, 30);
	TEST_TRUE(n3 != nullptr);
	TEST_FALSE(isNew);
	TEST_EQ(30, n3->data_);

	bool isNew2 = true;
	TEST_EQ(nullptr, tr.insert(std::string_view{}, &isNew2, false, 100));
	TEST_TRUE(isNew2);

	TEST_TRUE(tr.insert(std::string_view{"x"}, nullptr, false, 1) != nullptr);
})

TEST_FN(ternary, emptyTreeOps, eMulUtContinueOnFail, {
	TernaryTree<int> tr;
	TernaryTree<int>::InNode_t *pn = reinterpret_cast<TernaryTree<int>::InNode_t*>(
			static_cast<std::uintptr_t>(1));

	TEST_EQ(nullptr, tr.root());
	TEST_EQ(nullptr, tr.find(std::string_view{"a"}));
	TEST_EQ(nullptr, tr.search(std::string_view{"a"}, &pn));
	TEST_EQ(nullptr, pn);
	TEST_EQ(nullptr, tr.search_next(tr.root(), 'a'));
	TEST_EQ(nullptr, tr.search_last(tr.root(), 'a'));
	TEST_TRUE(tr.pack_nodes());
	TEST_TRUE(tr.is_packed());

	int keyVisits = 0;
	tr.traverse_key_pre([&keyVisits](auto*) { ++keyVisits; });
	TEST_EQ(0, keyVisits);

	int nodeVisits = 0;
	tr.traverse_all_pre([&nodeVisits](auto*) { ++nodeVisits; });
	TEST_EQ(0, nodeVisits);

	std::ostringstream keyOs;
	tr.print_key_pre(keyOs, true);
	TEST_TRUE(keyOs.str().empty());

	std::ostringstream allOs;
	tr.print_all_pre(allOs, true);
	TEST_TRUE(allOs.str().empty());
})

TEST_FN(ternary, strictPrefixPromotion, eMulUtContinueOnFail, {
	TernaryTree<int> tr;
	bool isNew = false;

	auto *abc = tr.insert(std::string_view{"abc"}, &isNew, false, 30);
	TEST_TRUE(abc != nullptr);
	TEST_TRUE(isNew);

	auto *ab = tr.insert(std::string_view{"ab"}, &isNew, false, 20);
	TEST_TRUE(ab != nullptr);
	TEST_TRUE(isNew);
	TEST_EQ(20, ab->data_);
	TEST_EQ(ab, tr.find(std::string_view{"ab"}));
	TEST_EQ(abc, tr.find(std::string_view{"abc"}));
})

TEST_FN(ternary, searchHelpersAndNodeRooted, eMulUtContinueOnFail, {
	TernaryTree<int> tr;
	bool isNew = false;
	tr.insert(std::string_view{"ab"}, &isNew, false, 20);
	tr.insert(std::string_view{"abc"}, &isNew, false, 30);
	tr.insert(std::string_view{"xyz"}, &isNew, false, 90);

	auto *rootA = tr.search_next(tr.root(), 'a');
	TEST_TRUE(rootA != nullptr);
	TEST_EQ(nullptr, tr.search_last(tr.root(), 'a'));

	auto *ab = tr.search_last(rootA->pEqNode_, 'b');
	TEST_TRUE(ab != nullptr);
	TEST_EQ(20, ab->data_);

	TernaryTree<int>::InNode_t *matched = nullptr;
	auto *abc = tr.search(rootA->pEqNode_, std::string_view{"bc"}, &matched);
	TEST_TRUE(abc != nullptr);
	TEST_TRUE(matched == abc);
	TEST_EQ(30, abc->data_);

	TEST_EQ(nullptr, tr.search_next(tr.root(), 'q'));
})

TEST_FN(ternary, outputSummary, eMulUtContinueOnFail, {
	TernaryTree<int> tr;
	bool isNew = false;
	tr.insert(std::string_view{"abc"}, &isNew, false, 10);
	tr.insert(std::string_view{"abd"}, &isNew, false, 20);
	tr.insert(std::string_view{"xyz"}, &isNew, false, 30);

	std::ostringstream os;
	os << tr;
	TEST_STR_EQ("7, 3, 3, 3\n", os.str().c_str());
})

TEST_FN(ternary, allocationFailureRewindsPartialInsert, eMulUtContinueOnFail, {
	using Tree = TernaryTree<int, ThrowingAlloc<ternary::KeyNode<int>>>;
	auto state = std::make_shared<ThrowingAllocState>();
	state->throwOn_ = 2;
	Tree tr{ThrowingAlloc<ternary::KeyNode<int>>{state}};

	bool threw = false;
	try {
		bool isNew = false;
		tr.insert(std::string_view{"abc"}, &isNew, false, 10);
	} catch (const std::bad_alloc&) {
		threw = true;
	}
	TEST_TRUE(threw);
	TEST_EQ(nullptr, tr.root());
	TEST_EQ(nullptr, tr.find(std::string_view{"abc"}));

	state->throwOn_ = -1;
	bool isNew = false;
	auto *x = tr.insert(std::string_view{"x"}, &isNew, false, 1);
	TEST_TRUE(x != nullptr);
	TEST_TRUE(isNew);
	TEST_EQ(1, x->data_);
})

TEST_FN(ternary, nonTrivialPayloadLifetime, eMulUtContinueOnFail, {
	TrackedVal::liveCnt_ = 0;
	{
		TernaryTree<TrackedVal> tr;
		bool isNew = false;

		auto *n1 = tr.insert(std::string_view{"abc"}, &isNew, false, 1);
		TEST_TRUE(n1 != nullptr);
		TEST_TRUE(TrackedVal::liveCnt_ >= 1);

		auto *n2 = tr.insert(std::string_view{"xyz"}, &isNew, false, 2);
		TEST_TRUE(n2 != nullptr);
		TEST_TRUE(TrackedVal::liveCnt_ >= 2);

		auto *n3 = tr.insert(std::string_view{"abc"}, &isNew, true, 3);
		TEST_TRUE(n3 != nullptr);
		TEST_EQ(3, n3->data_.v_);
	}

	TEST_EQ(0, TrackedVal::liveCnt_);
})

TEST_FN(ternary, packNodes, eMulUtContinueOnFail, {
	TernaryTree<int> tr;
	bool isNew = false;
	tr.insert(std::string_view{"abc"}, &isNew, false, 10);
	tr.insert(std::string_view{"abd"}, &isNew, false, 20);
	tr.insert(std::string_view{"xyz"}, &isNew, false, 30);

	TEST_TRUE(tr.pack_nodes());
	TEST_TRUE(tr.pack_nodes());
	TEST_TRUE(tr.is_packed());
	TEST_TRUE(tr.packed() == TernaryTree<int>::PackType::nodes);

	auto *pk = tr.find(std::string_view{"abc"});
	TEST_TRUE(pk != nullptr);
	TEST_EQ(10, pk->data_);

	pk = tr.find(std::string_view{"abd"});
	TEST_TRUE(pk != nullptr);
	TEST_EQ(20, pk->data_);

	TernaryTree<int>::InNode_t *pn = nullptr;
	pk = tr.search(std::string_view{"xyzu"}, &pn);
	TEST_TRUE(pk != nullptr);
	TEST_EQ(nullptr, pn);
	TEST_EQ(30, pk->data_);

	TEST_EQ(nullptr, tr.insert(std::string_view{"new"}, &isNew, false, 40));
})

TEST_FN(ternary, packWhole, eMulUtContinueOnFail, {
	TernaryTree<int> tr;
	bool isNew = false;
	auto *n1 = tr.insert(std::string_view{"abc"}, &isNew, false, 10);
	tr.insert(std::string_view{"abd"}, &isNew, false, 20);
	tr.insert(std::string_view{"xyz"}, &isNew, false, 30);

	TernaryTree<int> *packed = tr.pack_whole();
	TEST_TRUE(packed != nullptr);
	TEST_TRUE(packed->is_packed());
	TEST_TRUE(packed->packed() == TernaryTree<int>::PackType::whole);
	TEST_FALSE(tr.is_packed());

	auto *pk = packed->find(std::string_view{"abc"});
	TEST_TRUE(pk != nullptr);
	TEST_EQ(10, pk->data_);
	TEST_TRUE(pk != n1);

	pk = packed->find(std::string_view{"xyz"});
	TEST_TRUE(pk != nullptr);
	TEST_EQ(30, pk->data_);

	TEST_EQ(nullptr, packed->insert(std::string_view{"new"}, &isNew, false, 40));
	TernaryTree<int>::destroy_packed_whole(packed);
})

TEST_FN(ternary, packAlignment, eMulUtContinueOnFail, {
	using Tree = TernaryTree<int>;
	using PackAlignment = Tree::PackAlignment;

	static_assert(Tree::pack_alignment_size(PackAlignment::default_)
			>= alignof(Tree::KeyNode_t));
	static_assert(Tree::pack_alignment_size(PackAlignment::bytes32) >= 32);
	static_assert(Tree::pack_alignment_size(PackAlignment::bytes64) >= 64);
	static_assert(Tree::pack_alignment_size(PackAlignment::cacheline)
			>= Tree::pack_alignment_size(PackAlignment::default_));

	using OverAlignedTree = TernaryTree<OverAlignedVal>;
	using OverAlignedPackAlignment = OverAlignedTree::PackAlignment;
	static_assert(alignof(OverAlignedTree::KeyNode_t) > 32);
	static_assert(OverAlignedTree::pack_alignment_size(
			OverAlignedPackAlignment::bytes32)
			>= alignof(OverAlignedTree::KeyNode_t));

	{
		Tree tr;
		bool isNew = false;
		tr.insert(std::string_view{"a"}, &isNew, false, 10);
		TEST_TRUE(tr.pack_nodes(PackAlignment::bytes32));
		auto *pk = tr.find(std::string_view{"a"});
		TEST_TRUE(pk != nullptr);
		TEST_TRUE(is_aligned(pk,
				Tree::pack_alignment_size(PackAlignment::bytes32)));
	}

	{
		Tree tr;
		bool isNew = false;
		tr.insert(std::string_view{"a"}, &isNew, false, 20);
		Tree *packed = tr.pack_whole(PackAlignment::bytes64);
		TEST_TRUE(packed != nullptr);
		TEST_TRUE(is_aligned(packed,
				Tree::pack_alignment_size(PackAlignment::bytes64)));
		auto *pk = packed->find(std::string_view{"a"});
		TEST_TRUE(pk != nullptr);
		TEST_TRUE(is_aligned(pk,
				Tree::pack_alignment_size(PackAlignment::bytes64)));
		Tree::destroy_packed_whole(packed);
	}

	{
		Tree tr;
		bool isNew = false;
		tr.insert(std::string_view{"a"}, &isNew, false, 30);
		Tree *packed = tr.pack_whole(PackAlignment::cacheline);
		TEST_TRUE(packed != nullptr);
		TEST_TRUE(is_aligned(packed,
				Tree::pack_alignment_size(PackAlignment::cacheline)));
		auto *pk = packed->find(std::string_view{"a"});
		TEST_TRUE(pk != nullptr);
		TEST_TRUE(is_aligned(pk,
				Tree::pack_alignment_size(PackAlignment::cacheline)));
		Tree::destroy_packed_whole(packed);
	}

	{
		OverAlignedTree tr;
		bool isNew = false;
		tr.insert(std::string_view{"a"}, &isNew, false, 40);
		TEST_TRUE(tr.pack_nodes(OverAlignedPackAlignment::bytes32));
		auto *pk = tr.find(std::string_view{"a"});
		TEST_TRUE(pk != nullptr);
		TEST_TRUE(is_aligned(pk,
				OverAlignedTree::pack_alignment_size(
						OverAlignedPackAlignment::bytes32)));
		TEST_EQ(40, pk->data_.v_);
	}
})

TEST_FN(ternary, packedNonTrivialPayloadLifetime, eMulUtContinueOnFail, {
	TrackedVal::liveCnt_ = 0;
	{
		TernaryTree<TrackedVal> tr;
		bool isNew = false;
		tr.insert(std::string_view{"abc"}, &isNew, false, 1);
		tr.insert(std::string_view{"xyz"}, &isNew, false, 2);
		TEST_TRUE(tr.pack_nodes());
	}
	TEST_EQ(0, TrackedVal::liveCnt_);

	{
		TernaryTree<TrackedVal> tr;
		bool isNew = false;
		tr.insert(std::string_view{"abc"}, &isNew, false, 1);
		tr.insert(std::string_view{"xyz"}, &isNew, false, 2);
		auto *packed = tr.pack_whole();
		TEST_TRUE(packed != nullptr);
		TernaryTree<TrackedVal>::destroy_packed_whole(packed);
	}
	TEST_EQ(0, TrackedVal::liveCnt_);
})

TEST_FN(ternary, packNodesMoveOnlyPayload, eMulUtContinueOnFail, {
	TernaryTree<MoveOnlyVal> tr;
	bool isNew = false;
	tr.insert(std::string_view{"abc"}, &isNew, false, 10);
	tr.insert(std::string_view{"xyz"}, &isNew, false, 20);

	TEST_TRUE(tr.pack_nodes());

	auto *pk = tr.find(std::string_view{"abc"});
	TEST_TRUE(pk != nullptr);
	TEST_EQ(10, pk->data_.v_);

	pk = tr.find(std::string_view{"xyz"});
	TEST_TRUE(pk != nullptr);
	TEST_EQ(20, pk->data_.v_);
})

TEST_FN(ternary, packWholeMoveOnlyPayload, eMulUtContinueOnFail, {
	using Tree = TernaryTree<MoveOnlyVal>;
	Tree tr;
	bool isNew = false;
	tr.insert(std::string_view{"abc"}, &isNew, false, 10);
	tr.insert(std::string_view{"xyz"}, &isNew, false, 20);

	Tree *packed = tr.pack_whole<Tree::PackNodeCreate::move>();
	TEST_TRUE(packed != nullptr);
	TEST_TRUE(packed->is_packed());
	TEST_TRUE(packed->packed() == Tree::PackType::whole);

	auto *pk = packed->find(std::string_view{"abc"});
	TEST_TRUE(pk != nullptr);
	TEST_EQ(10, pk->data_.v_);

	pk = packed->find(std::string_view{"xyz"});
	TEST_TRUE(pk != nullptr);
	TEST_EQ(20, pk->data_.v_);

	Tree::destroy_packed_whole(packed);
})

static_assert(!std::is_copy_constructible_v<TernaryTree<int>>);
static_assert(!std::is_copy_assignable_v<TernaryTree<int>>);
static_assert(!std::is_move_constructible_v<TernaryTree<int>>);
static_assert(!std::is_move_assignable_v<TernaryTree<int>>);
