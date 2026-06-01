/*
@file sugar_unit.cpp

*/

#include <memory_resource>

#include "mul/base/sugar.hpp"

#include "mul/base/unit.h"

using namespace mul;

struct Tx {
	int n_{101};
	Tx() = default;
};

struct TxArg {
	int n_;
	std::string s_;

	TxArg(int n, std::string s) : n_(n), s_(std::move(s)) {}
};

struct TxInitSingle {
	int n_;
	std::string s_;

	TxInitSingle(int n, std::string s) : n_(n), s_(std::move(s)) {}
};

struct TxInitMulti {
	int n_;
	std::string s_;

	TxInitMulti(int n, std::string s) : n_(n), s_(std::move(s)) {}
};

struct TxInitSingleAlloc {
	int n_;
	std::string s_;

	TxInitSingleAlloc(int n, std::string s) : n_(n), s_(std::move(s)) {}
};

struct TxInitMultiAlloc {
	int n_;
	std::string s_;

	TxInitMultiAlloc(int n, std::string s) : n_(n), s_(std::move(s)) {}
};

struct TxInitSingleFactory {
	int n_;
	std::string s_;

	TxInitSingleFactory(int n, std::string s) : n_(n), s_(std::move(s)) {}
};

struct TxSingletonCustom {
	int level_{0};
};

inline TxSingletonCustom *make_tx_singleton_custom() {
	auto *p = new TxSingletonCustom{};
	p->level_ = 42;
	return p;
}

struct TxMultitonCustom {
	int id_{0};
};

inline TxMultitonCustom *make_tx_multiton_custom() {
	auto *p = new TxMultitonCustom{};
	p->id_ = 77;
	return p;
}

enum class toStrTestEnum {
	a = -3,
	b = 7,
};

template<typename T>
struct TaggedAlloc {
	using value_type = T;

	int tag_;

	TaggedAlloc() : tag_(0) {}
	explicit TaggedAlloc(int tag) : tag_(tag) {}

	template<typename U>
	TaggedAlloc(const TaggedAlloc<U> &other) : tag_(other.tag_) {}

	T *allocate(size_t n) { return std::allocator<T>{}.allocate(n); }

	void deallocate(T *p, size_t n) { std::allocator<T>{}.deallocate(p, n); }

	template<typename U>
	friend struct TaggedAlloc;
};

struct CountingMr : std::pmr::memory_resource {
	std::pmr::memory_resource *upstream_{std::pmr::new_delete_resource()};
	size_t alloc_calls_{0};
	size_t dealloc_calls_{0};
	size_t bytes_alloc_{0};
	size_t bytes_dealloc_{0};

	void *do_allocate(size_t bytes, size_t alignment) override {
		++alloc_calls_;
		bytes_alloc_ += bytes;
		return upstream_->allocate(bytes, alignment);
	}

	void do_deallocate(void *p, size_t bytes, size_t alignment) override {
		++dealloc_calls_;
		bytes_dealloc_ += bytes;
		upstream_->deallocate(p, bytes, alignment);
	}

	bool do_is_equal(const std::pmr::memory_resource &other)
			const noexcept override
	{
		return this == &other;
	}
};

TEST_FN(DefaultFactory, _, eMulUtContinueOnFail, {
	DefaultFactory<Tx> txMkr;
	Tx *p = txMkr.make();
	TEST_TRUE(p != nullptr);
	TEST_EQ(101, p->n_);
	txMkr.destroy(p);

	auto up = txMkr.mk_unique();
	TEST_TRUE(up != nullptr);
	TEST_EQ(101, up->n_);

	auto sp = txMkr.mk_shared();
	TEST_TRUE(sp != nullptr);
	TEST_EQ(101, sp->n_);
})

TEST_FN(DefaultFactory, ctor_forward_to_allocator, eMulUtContinueOnFail, {
	DefaultFactory<Tx, TaggedAlloc> txMkr{77};
	auto &baseAlloc = static_cast<TaggedAlloc<Tx>&>(txMkr);
	TEST_EQ(77, baseAlloc.tag_);

	Tx *p = txMkr.make();
	TEST_TRUE(p != nullptr);
	txMkr.destroy(p);
})

TEST_FN(DefaultFactory, pmr_allocator_with_resource, eMulUtContinueOnFail, {
	CountingMr mr;
	DefaultFactory<Tx, std::pmr::polymorphic_allocator> txMkr{&mr};

	Tx *p = txMkr.make();
	TEST_TRUE(p != nullptr);
	TEST_EQ(101, p->n_);
	TEST_EQ((size_t)1, mr.alloc_calls_);

	txMkr.destroy(p);
	TEST_EQ((size_t)1, mr.dealloc_calls_);
	TEST_EQ(mr.bytes_alloc_, mr.bytes_dealloc_);

	{
		auto up = txMkr.mk_unique();
		TEST_TRUE(up != nullptr);
		TEST_EQ(101, up->n_);
	}

	{
		auto sp = txMkr.mk_shared();
		TEST_TRUE(sp != nullptr);
		TEST_EQ(101, sp->n_);
	}

	TEST_TRUE(mr.alloc_calls_ >= (size_t)3);
	TEST_EQ(mr.alloc_calls_, mr.dealloc_calls_);
	TEST_EQ(mr.bytes_alloc_, mr.bytes_dealloc_);
})

TEST_FN(DefaultFactory, tuple_ctor_args, eMulUtContinueOnFail, {
	using TxArgFactory_t = DefaultFactory<TxArg, std::allocator,
			std::tuple<int, std::string>>;

	TxArgFactory_t txMkr{TxArgFactory_t::ctor_args_type{202, "abc"}};

	TxArg *p = txMkr.make();
	TEST_TRUE(p != nullptr);
	TEST_EQ(202, p->n_);
	TEST_STR_EQ("abc", p->s_.c_str());
	txMkr.destroy(p);

	auto up = txMkr.mk_unique();
	TEST_TRUE(up != nullptr);
	TEST_EQ(202, up->n_);
	TEST_STR_EQ("abc", up->s_.c_str());

	auto sp = txMkr.mk_shared();
	TEST_TRUE(sp != nullptr);
	TEST_EQ(202, sp->n_);
	TEST_STR_EQ("abc", sp->s_.c_str());
})

TEST_FN(DefaultFactory, tuple_ctor_args_with_pmr, eMulUtContinueOnFail, {
	using TxArgPmrFactory_t = DefaultFactory<TxArg,
			std::pmr::polymorphic_allocator, std::tuple<int, std::string>>;

	CountingMr mr;
	TxArgPmrFactory_t txMkr{{303, "pmr"}, &mr};

	TxArg *p = txMkr.make();
	TEST_TRUE(p != nullptr);
	TEST_EQ(303, p->n_);
	TEST_STR_EQ("pmr", p->s_.c_str());
	txMkr.destroy(p);

	{
		auto up = txMkr.mk_unique();
		TEST_TRUE(up != nullptr);
		TEST_EQ(303, up->n_);
		TEST_STR_EQ("pmr", up->s_.c_str());
	}

	{
		auto sp = txMkr.mk_shared();
		TEST_TRUE(sp != nullptr);
		TEST_EQ(303, sp->n_);
		TEST_STR_EQ("pmr", sp->s_.c_str());
	}

	TEST_TRUE(mr.alloc_calls_ >= (size_t)3);
	TEST_EQ(mr.alloc_calls_, mr.dealloc_calls_);
	TEST_EQ(mr.bytes_alloc_, mr.bytes_dealloc_);
})

TEST_FN(DefaultFactory, alias_helper_with_args, eMulUtContinueOnFail, {
	using TxArgFactory_t = DefaultFactoryWithArgs<
			TxArg, std::allocator, int, std::string>;

	TxArgFactory_t txMkr{{404, "alias"}};

	TxArg *p = txMkr.make();
	TEST_TRUE(p != nullptr);
	TEST_EQ(404, p->n_);
	TEST_STR_EQ("alias", p->s_.c_str());
	txMkr.destroy(p);
})

TEST_FN(DefaultFactory, bind_make_callable, eMulUtContinueOnFail, {
	using TxArgFactory_t = DefaultFactoryWithArgs<
			TxArg, std::allocator, int, std::string>;

	TxArgFactory_t txMkr{{505, "bind"}};
	auto create_fn = txMkr.bind_make();

	TxArg *p = create_fn();
	TEST_TRUE(p != nullptr);
	TEST_EQ(505, p->n_);
	TEST_STR_EQ("bind", p->s_.c_str());
	txMkr.destroy(p);

	TxArg *p2 = create_fn();
	TEST_TRUE(p2 != nullptr);
	TEST_EQ(505, p2->n_);
	TEST_STR_EQ("bind", p2->s_.c_str());
	txMkr.destroy(p2);
})

TEST_FN(ObjFactory, per_call_args, eMulUtContinueOnFail, {
	ObjFactory<TxArg> txMkr;

	TxArg *p = txMkr.make(601, "obj");
	TEST_TRUE(p != nullptr);
	TEST_EQ(601, p->n_);
	TEST_STR_EQ("obj", p->s_.c_str());
	txMkr.destroy(p);

	auto up = txMkr.mk_unique(602, "uniq");
	TEST_TRUE(up != nullptr);
	TEST_EQ(602, up->n_);
	TEST_STR_EQ("uniq", up->s_.c_str());

	auto sp = txMkr.mk_shared(603, "shd");
	TEST_TRUE(sp != nullptr);
	TEST_EQ(603, sp->n_);
	TEST_STR_EQ("shd", sp->s_.c_str());
})

TEST_FN(ObjFactory, bind_make_callable, eMulUtContinueOnFail, {
	ObjFactory<TxArg> txMkr;
	auto create_fn = txMkr.bind_make(701, std::string{"cb"});

	TxArg *p1 = create_fn();
	TEST_TRUE(p1 != nullptr);
	TEST_EQ(701, p1->n_);
	TEST_STR_EQ("cb", p1->s_.c_str());

	TxArg *p2 = create_fn();
	TEST_TRUE(p2 != nullptr);
	TEST_EQ(701, p2->n_);
	TEST_STR_EQ("cb", p2->s_.c_str());

	txMkr.destroy(p1);
	txMkr.destroy(p2);
})

TEST_FN(ObjFactory, pmr_allocator_with_resource_mk, eMulUtContinueOnFail, {
	CountingMr mr;
	ObjFactory<TxArg, std::pmr::polymorphic_allocator> txMkr{&mr};

	{
		auto up = txMkr.mk_unique(651, "pmr-up");
		TEST_TRUE(up != nullptr);
		TEST_EQ(651, up->n_);
		TEST_STR_EQ("pmr-up", up->s_.c_str());
	}

	{
		auto sp = txMkr.mk_shared(652, "pmr-sp");
		TEST_TRUE(sp != nullptr);
		TEST_EQ(652, sp->n_);
		TEST_STR_EQ("pmr-sp", sp->s_.c_str());
	}

	TEST_TRUE(mr.alloc_calls_ >= (size_t)2);
	TEST_EQ(mr.alloc_calls_, mr.dealloc_calls_);
	TEST_EQ(mr.bytes_alloc_, mr.bytes_dealloc_);
})

TEST_FN(ObjFactory, ctor_forward_to_allocator, eMulUtContinueOnFail, {
	ObjFactory<TxArg, TaggedAlloc> txMkr{88};
	auto &baseAlloc = static_cast<TaggedAlloc<TxArg>&>(txMkr);
	TEST_EQ(88, baseAlloc.tag_);

	TxArg *p = txMkr.make(801, "alloc");
	TEST_TRUE(p != nullptr);
	txMkr.destroy(p);
})

TEST_FN(Singleton, _, eMulUtContinueOnFail, {
	using SingleTx_t = Singleton<Tx>;
	auto *p = SingleTx_t::instance();
	TEST_EQ(101, p->n_);
	++p->n_;
	TEST_EQ(102, p->n_);
	TEST_EQ(102, SingleTx_t::instance()->n_);
})

TEST_FN(Singleton, custom_create_fn, eMulUtContinueOnFail, {
	using SingleCustom_t = Singleton<TxSingletonCustom,
			make_tx_singleton_custom>;

	auto *p = SingleCustom_t::instance();
	TEST_TRUE(p != nullptr);
	TEST_EQ(42, p->level_);
	TEST_EQ(p, SingleCustom_t::instance());
})

TEST_FN(Multiton, tag_type_keys, eMulUtContinueOnFail, {
	struct TagA {};
	struct TagB {};

	using A_t = Multiton<Tx, TagA>;
	using B_t = Multiton<Tx, TagB>;

	auto *pa1 = A_t::instance();
	auto *pa2 = A_t::instance();
	auto *pb1 = B_t::instance();

	TEST_EQ(pa1, pa2);
	TEST_NE(pa1, pb1);
})

TEST_FN(Multiton, value_tags, eMulUtContinueOnFail, {
	using V5a_t = MultitonV<Tx, 5>;
	using V5b_t = MultitonV<Tx, 5>;
	using V6_t = MultitonV<Tx, 6>;

	auto *p5a = V5a_t::instance();
	auto *p5b = V5b_t::instance();
	auto *p6 = V6_t::instance();

	TEST_EQ(p5a, p5b);
	TEST_NE(p5a, p6);
})

TEST_FN(Multiton, str_literal_value_tags, eMulUtContinueOnFail, {
	using Ta_t = MultitonV<Tx, StrLiteral<5>{"TagA"}>;
	using Tb_t = MultitonV<Tx, StrLiteral{"TagB"}>;

	auto *pa1 = Ta_t::instance();
	auto *pa2 = Ta_t::instance();
	auto *pb1 = Tb_t::instance();

	TEST_EQ(pa1, pa2);
	TEST_NE(pa1, pb1);
})

TEST_FN(Multiton, custom_create_fn, eMulUtContinueOnFail, {
	struct TagA {};
	struct TagB {};

	using A_t = Multiton<TxMultitonCustom, TagA, make_tx_multiton_custom>;
	using B_t = Multiton<TxMultitonCustom, TagB, make_tx_multiton_custom>;

	auto *pa1 = A_t::instance();
	auto *pa2 = A_t::instance();
	auto *pb1 = B_t::instance();

	TEST_TRUE(pa1 != nullptr);
	TEST_TRUE(pb1 != nullptr);
	TEST_EQ(77, pa1->id_);
	TEST_EQ(77, pb1->id_);
	TEST_EQ(pa1, pa2);
	TEST_NE(pa1, pb1);
})

TEST_FN(OrderedInst, distinct_instances, eMulUtContinueOnFail, {
	using I0_t = OrderedInst<Tx, 0>;
	using I1_t = OrderedInst<Tx, 1>;
	using I2_t = OrderedInst<Tx, 2>;

	auto *p0a = I0_t::instance();
	auto *p0b = I0_t::instance();
	auto *p1 = I1_t::instance();
	auto *p2 = I2_t::instance();

	TEST_EQ(p0a, p0b);
	TEST_NE(p0a, p1);
	TEST_NE(p1, p2);
})

TEST_FN(InitSingleton, init_with_args, eMulUtContinueOnFail, {
	using SingleTx_t = InitSingleton<TxInitSingle>;

	TEST_EQ(nullptr, SingleTx_t::instance());

	auto *p = SingleTx_t::init(5, "abc");
	TEST_TRUE(p != nullptr);
	TEST_EQ(5, p->n_);
	TEST_STR_EQ("abc", p->s_.c_str());
	TEST_EQ(p, SingleTx_t::instance());

	// Subsequent init calls should keep the original instance.
	auto *p2 = SingleTx_t::init(99, "zzz");
	TEST_EQ(p, p2);
	TEST_EQ(5, p2->n_);
	TEST_STR_EQ("abc", p2->s_.c_str());
})

TEST_FN(InitSingleton, init_with_custom_creator_pmr, eMulUtContinueOnFail, {
	using SingleAllocTx_t = InitSingleton<TxInitSingleAlloc>;

	CountingMr mr;
	ObjFactory<TxInitSingleAlloc, std::pmr::polymorphic_allocator> fx{&mr};

	auto *p = SingleAllocTx_t::init_with(
			[&fx](int n, std::string s) {
				return fx.make(n, std::move(s));
			}, 17, "pmr-single");
	TEST_TRUE(p != nullptr);
	TEST_EQ(17, p->n_);
	TEST_STR_EQ("pmr-single", p->s_.c_str());
	TEST_EQ((size_t)1, mr.alloc_calls_);

	auto *p2 = SingleAllocTx_t::init_with(
			[&fx](int n, std::string s) {
				return fx.make(n, std::move(s));
			}, 99, "ignored");
	TEST_EQ(p, p2);
	TEST_EQ(17, p2->n_);
	TEST_STR_EQ("pmr-single", p2->s_.c_str());
	TEST_EQ((size_t)1, mr.alloc_calls_);
})

TEST_FN(InitSingleton, init_from_factory_pmr, eMulUtContinueOnFail, {
	using SingleFx_t = InitSingleton<TxInitSingleFactory>;

	CountingMr mr;
	ObjFactory<TxInitSingleFactory, std::pmr::polymorphic_allocator> fx{&mr};

	auto *p = SingleFx_t::init_from_factory(fx, 77, "fx-single");
	TEST_TRUE(p != nullptr);
	TEST_EQ(77, p->n_);
	TEST_STR_EQ("fx-single", p->s_.c_str());
	TEST_EQ((size_t)1, mr.alloc_calls_);

	auto *p2 = SingleFx_t::init_from_factory(fx, 99, "ignored");
	TEST_EQ(p, p2);
	TEST_EQ(77, p2->n_);
	TEST_STR_EQ("fx-single", p2->s_.c_str());
	TEST_EQ((size_t)1, mr.alloc_calls_);
})

TEST_FN(InitMultiton, tag_type_keys, eMulUtContinueOnFail, {
	struct TagA {};
	struct TagB {};

	using A_t = InitMultiton<TxInitMulti, TagA>;
	using B_t = InitMultiton<TxInitMulti, TagB>;

	TEST_EQ(nullptr, A_t::instance());
	TEST_EQ(nullptr, B_t::instance());

	auto *pa1 = A_t::init(11, "A");
	auto *pa2 = A_t::init(99, "Z");
	auto *pb1 = B_t::init(22, "B");

	TEST_EQ(pa1, pa2);
	TEST_NE(pa1, pb1);
	TEST_EQ(11, pa1->n_);
	TEST_STR_EQ("A", pa1->s_.c_str());
	TEST_EQ(22, pb1->n_);
	TEST_STR_EQ("B", pb1->s_.c_str());
})

TEST_FN(InitMultiton, value_tags, eMulUtContinueOnFail, {
	using V1_t = InitMultitonV<TxInitMulti, 1>;
	using V2_t = InitMultitonV<TxInitMulti, 2>;

	auto *p1 = V1_t::init(31, "V1");
	auto *p2 = V2_t::init(32, "V2");

	TEST_NE(p1, p2);
	TEST_EQ(31, p1->n_);
	TEST_STR_EQ("V1", p1->s_.c_str());
	TEST_EQ(32, p2->n_);
	TEST_STR_EQ("V2", p2->s_.c_str());
})

TEST_FN(InitMultiton, init_from_factory_pmr, eMulUtContinueOnFail, {
	struct TagA {};
	struct TagB {};

	using A_t = InitMultiton<TxInitMultiAlloc, TagA>;
	using B_t = InitMultiton<TxInitMultiAlloc, TagB>;

	CountingMr mrA;
	CountingMr mrB;
	ObjFactory<TxInitMultiAlloc, std::pmr::polymorphic_allocator> fxA{&mrA};
	ObjFactory<TxInitMultiAlloc, std::pmr::polymorphic_allocator> fxB{&mrB};

	auto *pa1 = A_t::init_from_factory(fxA, 31, "A-pmr");
	auto *pb1 = B_t::init_from_factory(fxB, 41, "B-pmr");

	TEST_TRUE(pa1 != nullptr);
	TEST_TRUE(pb1 != nullptr);
	TEST_NE(pa1, pb1);
	TEST_EQ(31, pa1->n_);
	TEST_STR_EQ("A-pmr", pa1->s_.c_str());
	TEST_EQ(41, pb1->n_);
	TEST_STR_EQ("B-pmr", pb1->s_.c_str());

	TEST_EQ((size_t)1, mrA.alloc_calls_);
	TEST_EQ((size_t)1, mrB.alloc_calls_);

	auto *pa2 = A_t::init_from_factory(fxA, 99, "ignored");
	TEST_EQ(pa1, pa2);
	TEST_EQ(31, pa2->n_);
	TEST_STR_EQ("A-pmr", pa2->s_.c_str());
	TEST_EQ((size_t)1, mrA.alloc_calls_);
})

TEST_FN(InitMultiton, init_with_custom_creator, eMulUtContinueOnFail, {
	struct TagC {};
	struct TagD {};

	using C_t = InitMultiton<TxInitMultiAlloc, TagC>;
	using D_t = InitMultiton<TxInitMultiAlloc, TagD>;

	auto *pc = C_t::init_with([](int n, std::string s) {
		return new TxInitMultiAlloc(n, std::move(s));
	}, 51, "C");
	auto *pd = D_t::init_with([](int n, std::string s) {
		return new TxInitMultiAlloc(n, std::move(s));
	}, 52, "D");

	TEST_TRUE(pc != nullptr);
	TEST_TRUE(pd != nullptr);
	TEST_NE(pc, pd);
	TEST_EQ(51, pc->n_);
	TEST_STR_EQ("C", pc->s_.c_str());
	TEST_EQ(52, pd->n_);
	TEST_STR_EQ("D", pd->s_.c_str());

	auto *pc2 = C_t::init_with([](int, std::string) {
		return new TxInitMultiAlloc(0, "");
	}, 0, "");
	TEST_EQ(pc, pc2);
	TEST_EQ(51, pc2->n_);
	TEST_STR_EQ("C", pc2->s_.c_str());
})

TEST_FN(to_str, _, eMulUtContinueOnFail, {
	TEST_STR_EQ("100", to_str(100).c_str());
	TEST_STR_EQ(std::to_string(1.5f).c_str(), to_str(1.5f).c_str());
	TEST_STR_EQ(std::to_string(2.0).c_str(), to_str(2.0).c_str());
	TEST_TRUE(to_str(0.5).find('.') != std::string::npos);
	TEST_STR_EQ("c", to_str('c').c_str());
	TEST_STR_EQ("u", to_str((unsigned char)'u').c_str());
	TEST_STR_EQ("hello", to_str("hello").c_str());
	TEST_STR_EQ("(null)", to_str(static_cast<const char*>(nullptr)).c_str());
	TEST_STR_EQ("hello", to_str(StrLiteral{"hello"}).c_str());
	TEST_STR_EQ("7", to_str(toStrTestEnum::b).c_str());
	TEST_STR_EQ("-3", to_str(toStrTestEnum::a).c_str());

	std::string_view sv{"sv"};
	TEST_STR_EQ("sv", to_str(sv).c_str());

	std::string testString = "world";
	TEST_STR_EQ("world", to_str(testString).c_str());

	char sMutable[] = "mutable";
	TEST_STR_EQ("mutable", to_str(sMutable).c_str());

	// Test pointer serialization (just ensuring compilation map doesn't fail
	// uniquely)
	int localInt = 5;
	void* pVoid = &localInt;
	const void* pcVoid = &localInt;
	int *pInt = &localInt;
	TEST_TRUE(to_str(pVoid).find("0x") != std::string::npos ||
			to_str(pVoid).length() > 3);
	TEST_TRUE(to_str(pcVoid).find("0x") != std::string::npos ||
			to_str(pcVoid).length() > 3);
	TEST_TRUE(to_str(pInt).find("0x") != std::string::npos ||
			to_str(pInt).length() > 3);
})

TEST_FN(concat2str, _, eMulUtContinueOnFail, {
	auto s = concat2str("xyz", ':', 2);
	TEST_STR_EQ("xyz:2", s.c_str());

	std::string_view svPart{"sv"};
	auto sSv = concat2str(svPart, '!');
	TEST_STR_EQ("sv!", sSv.c_str());

	// Test empty pack fold expression evaluates to empty string
	auto sEmpty = concat2str();
	TEST_STR_EQ("", sEmpty.c_str());

	// Test massive expansion
	auto sBig = concat2str("A", 1, "B", 2, "C", 3);
	TEST_STR_EQ("A1B2C3", sBig.c_str());
})
