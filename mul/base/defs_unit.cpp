/*

@file defs_unit.cpp

*/

#include <cstdint>
#include <array>
#include <forward_list>
#include <iostream>
#include <sstream>
#include <vector>

#include "mul/base/defs.hpp"
#include "mul/base/unit.h"

using namespace mul;

static_assert(ArrLikeRng_c<std::array<int, 3>>);
static_assert(ArrLikeRng_c<std::vector<int>>);
static_assert(!ArrLikeRng_c<std::forward_list<int>>);

struct Dummy {
	int nx_;
	Dummy(int x) : nx_{x} {}
	~Dummy() { nx_ = 237; }

	void print(std::ostream &os=std::cout) { os << nx_; }

	void print() { std::cout << nx_; }
};

struct Ninty2 {
	int na_{92};
};

struct Dx : Ninty2, Dummy {
	int ny_;
	Dx(int x, int y) : Dummy(x), ny_{y}
	{}
};

TEST_FN(mulDefs, RMV_CONST_CAST, eMulUtContinueOnFail, {
	Dx v{101, 280};
	Dummy &dr{RMV_CONST_CAST(Dummy&, v)};
	TEST_EQ(101, dr.nx_);
	dr.nx_ = 237;
	TEST_EQ(237, v.nx_);
	TEST_EQ(280, v.ny_);

	Dummy *px{RMV_CONST_CAST(Dummy*, &v)};
	TEST_EQ(237, px->nx_);
	px->nx_ = 101;
	TEST_EQ(101, v.nx_);
})

TEST_FN(mulDefs, invoke, eMulUtContinueOnFail, {
	Dummy d0{237};
	//INVOKE_AS_OBJ(d0, print)(std::cout);
})

TEST_FN(mulDefs, k2ref, eMulUtContinueOnFail, {
	Dx v{101, 280};
	Dummy &dr{rm_const<Dummy>(v)};
	TEST_EQ(101, dr.nx_);
	dr.nx_ = 237;
	TEST_EQ(237, v.nx_);
	TEST_EQ(280, v.ny_);

	Dummy *px{rm_const<Dummy>(&v)};
	TEST_EQ(237, px->nx_);
	px->nx_ = 101;
	TEST_EQ(101, v.nx_);
})

// doesn't work
/*
#define DO_INVOKE(_inv, _obj) _inv(_obj, print)

#define DO_PRINT(param, _obj) _obj.print(param)

TEST_FN(mulDefs, FOR_EACH, eMulUtContinueOnFail, {
	Dummy d0{237};
	Dummy d1{237};
	INVOKE_AS_OBJ(d0, print)(std::cout);
	//MUL_FOR_EACH_X(DO_INVOKE, INVOKE_AS_OBJ, d0, d1)
	MUL_FOR_EACH_X(DO_PRINT, std::cout, d0, d1)
})
*/

TEST_FN(mulDefs, Concepts, eMulUtContinueOnFail, {
	// Class_c
	TEST_TRUE(Class_c<Dx>);
	TEST_TRUE(Class_c<Dummy>);
	TEST_TRUE(Class_c<std::string>);
	TEST_FALSE(Class_c<int>);
	TEST_FALSE(Class_c<int*>);

	// StringAble_c
	TEST_TRUE(StringAble_c<std::string>);
	TEST_TRUE(StringAble_c<const char*>);
	TEST_FALSE(StringAble_c<int>);

	// StrViewAble_c
	TEST_TRUE(StrViewAble_c<std::string_view>);
	TEST_TRUE(StrViewAble_c<std::string>);
	TEST_TRUE(StrViewAble_c<const char*>);
	TEST_FALSE(StrViewAble_c<int>);

	// Enum_c
	enum Color { Red, Green, Blue };
	enum class Status { OK, Error };
	TEST_TRUE(Enum_c<Color>);
	TEST_TRUE(Enum_c<Status>);
	TEST_FALSE(Enum_c<int>);

	// IntConvertible_c
	TEST_TRUE(IntConvertible_c<int>);
	TEST_TRUE(IntConvertible_c<unsigned>);
	TEST_TRUE(IntConvertible_c<long long>);
	TEST_TRUE(IntConvertible_c<Color>);
	TEST_TRUE(IntConvertible_c<Status>);
	TEST_FALSE(IntConvertible_c<float>);
	TEST_FALSE(IntConvertible_c<std::string>);

	// NoArgCallable_c
	auto fn_void = []() {};
	auto fn_int = []() { return 42; };
	TEST_TRUE((NoArgCallable_c<decltype(fn_void), void>));
	TEST_TRUE((NoArgCallable_c<decltype(fn_int), int>));
	TEST_FALSE((NoArgCallable_c<decltype(fn_int), void>));

	// IsAnyOf_c
	TEST_TRUE((IsAnyOf_c<int, int, float, double>));
	TEST_TRUE((IsAnyOf_c<double, int, float, double>));
	TEST_FALSE((IsAnyOf_c<char, int, float, double>));
})

TEST_FN(mulDefs, is_const_iterator, eMulUtContinueOnFail, {
	std::vector<int> vec{1, 2, 3};

	TEST_FALSE(is_const_iterator_v<std::vector<int>::iterator>);
	TEST_TRUE(is_const_iterator_v<std::vector<int>::const_iterator>);

	TEST_FALSE(is_const_iterator_v<int*>);
	TEST_TRUE(is_const_iterator_v<const int*>);
})

TEST_FN(mulDefs, AllocObserver, eMulUtContinueOnFail, {
	// Test NoopAllocObserver satisfies AllocObserver_c
	TEST_TRUE(AllocObserver_c<NoopAllocObserver>);

	NoopAllocObserver obs1;
	NoopAllocObserver obs2;
	obs1.on_allocated(10, 4);
	obs1.on_alloc_fail(5, 8);
	obs1.on_deallocate(10, 4);
	TEST_TRUE(obs1 == obs2);
})

TEST_FN(mulDefs, trivial_classes, eMulUtContinueOnFail, {
	// SizedBuf
	char buffer[64];
	SizedBuf sb{buffer, sizeof(buffer)};
	TEST_EQ(buffer, sb.buf_);
	TEST_EQ(64ul, sb.sz_);

	// Void
	Void v;
	TEST_EQ(sizeof(Void), sizeof(v));

	// NoLock - use lambda with NO_TSA since we intentionally do try_lock()
	// after lock()
	[]() NO_TSA {
		NoLock lock;
		lock.lock();
		TEST_TRUE(lock.try_lock());
		lock.unlock();
		TEST_EQ(nullptr, lock.native_handle());
	}();

	// Noop0
	Noop0 noop0;
	noop0();  // Should compile and do nothing

	// Noop
	Noop noop;
	int *p = nullptr;
	noop(p);  // Should compile and do nothing
	noop((Dummy*)nullptr);  // Should work with any pointer type
})

TEST_FN(mulDefs, int_conversions, eMulUtContinueOnFail, {
	enum Color { Red = 0, Green = 1, Blue = 2 };
	enum class Status : int { OK = 0, Error = -1 };

	// int_
	TEST_EQ(1, int_(Green));
	TEST_EQ(0, int_(Status::OK));
	TEST_EQ(-1, int_(Status::Error));
	TEST_EQ(42, int_(42));
	TEST_EQ(-100, int_(-100));

	// uint_
	TEST_EQ(2u, uint_(Blue));
	TEST_EQ(0u, uint_(Status::OK));
	TEST_EQ(100u, uint_(100));

	// to_int
	TEST_EQ(static_cast<int64_t>(1), to_int<int64_t>(Green));
	TEST_EQ(static_cast<uint8_t>(2), to_int<uint8_t>(Blue));
	TEST_EQ(static_cast<short>(-1), to_int<short>(Status::Error));
})

TEST_FN(mulDefs, fn, eMulUtContinueOnFail, {
	int n3 = 405;
	mul::fn::construct<int>(&n3, 101);
	TEST_EQ(101, n3);

	char buf[sizeof(Dummy)];
	mul::fn::construct<Dummy>(buf, 280);

	Dummy *pd = (Dummy*)(&buf[0]);
	TEST_EQ(280, pd->nx_);

	mul::fn::destruct<Dummy>(pd);

	TEST_TRUE(mul::fn::is_even(2));
	TEST_TRUE(mul::fn::is_even(2576));
	TEST_TRUE(mul::fn::is_even(3324632ul));
	TEST_TRUE(mul::fn::is_even(2789456772ll));
	TEST_FALSE(mul::fn::is_even(1));
	TEST_FALSE(mul::fn::is_even(997));
	TEST_FALSE(mul::fn::is_even(3324631ul));
	TEST_FALSE(mul::fn::is_even(2789456777ll));

	using mul::fn::is_power2;
	TEST_TRUE(is_power2(1));
	TEST_TRUE(is_power2(2));
	TEST_TRUE(is_power2(2<<11));
	TEST_TRUE(is_power2(2ul<<37));
	TEST_TRUE(is_power2(2ll<<43));
	TEST_FALSE(is_power2(3));
	TEST_FALSE(is_power2(234456));

	// Test noop functions
	mul::fn::noop();
	mul::fn::noop(1, 2, 3);
	mul::fn::noop("test", 3.14, nullptr);
	mul::fn::noop_tptr((int*)nullptr);
	mul::fn::noop_vptr(nullptr);
	mul::fn::noop_vptr(&n3);

	// Test std_del
	int *pi = new int(42);
	mul::fn::std_del(pi);
	Dummy *pDummy = new Dummy(100);
	mul::fn::std_del(pDummy);
})

TEST_FN(mulDefs, str_utils, eMulUtContinueOnFail, {
	// str_literal_len
	TEST_EQ(5ul, str_literal_len("hello"));
	TEST_EQ(0ul, str_literal_len(""));
	TEST_EQ(11ul, str_literal_len("hello world"));

	// str_v
	std::string_view sv = str_v("test");
	TEST_EQ(4ul, sv.size());
	TEST_STR_EQ("test", std::string(sv).c_str());

	std::string_view empty_sv = str_v("");
	TEST_EQ(0ul, empty_sv.size());
})

TEST_FN(mulDefs, StrLiteral, eMulUtContinueOnFail, {
	constexpr StrLiteral lit{"hello"};
	TEST_EQ(6ul, lit.size());  // Includes null terminator
	TEST_STR_EQ("hello", lit.c_str());

	constexpr StrLiteral<0> empty_lit;
	TEST_EQ(0ul, empty_lit.size());
	TEST_STR_EQ("", empty_lit.c_str());
})

TEST_FN(mulDefs, Construct_StdDel, eMulUtContinueOnFail, {
	// Test Construct functor
	char buf[sizeof(Dummy)];
	Construct construct;
	construct((Dummy*)buf, 999);
	Dummy *pd = (Dummy*)buf;
	TEST_EQ(999, pd->nx_);
	pd->~Dummy();

	// Test StdDel functor
	StdDel stdDel;
	Dummy *pNew = new Dummy(123);
	TEST_EQ(123, pNew->nx_);
	stdDel(pNew);  // Deletes the object
})

struct ObjOutTestObj {
	int value_ = 0;
};

inline std::ostream &operator << (std::ostream &os, const ObjOutTestObj &obj)
{
	return os << "ObjOutTestObj{" << obj.value_ << "}";
}

struct ObjOutNonStreamable {
	int value_ = 0;
};

TEST_FN(mulDefs, ObjOut2Ostream, eMulUtContinueOnFail, {
	std::ostringstream os;
	ObjOut2Ostream<std::ostringstream> out;

	std::ostringstream &r0 = out(os, 237);
	TEST_EQ(&os, &r0);
	TEST_STR_EQ("237", os.str().c_str());

	std::ostringstream &r1 = out(os, ObjOutTestObj{280});
	TEST_EQ(&os, &r1);
	TEST_STR_EQ("237ObjOutTestObj{280}", os.str().c_str());
})

TEST_FN(mulDefs, ObjOutNoop, eMulUtContinueOnFail, {
	std::ostringstream os;
	os << "prefix";
	ObjOutNoop<std::ostringstream> out;

	std::ostringstream &r0 = out(os, ObjOutNonStreamable{101});
	TEST_EQ(&os, &r0);
	TEST_STR_EQ("prefix", os.str().c_str());

	std::ostringstream &r1 = out(os, 280);
	TEST_EQ(&os, &r1);
	TEST_STR_EQ("prefix", os.str().c_str());
})

// Test class for HasOut2OsFn_c
struct Printable {
	int value_;
	Printable(int v) : value_{v} {}

	std::ostream& out2os(std::ostream& os) const {
		os << "Printable(" << value_ << ")";
		return os;
	}
};

TEST_FN(mulDefs, HasOut2OsFn, eMulUtContinueOnFail, {
	TEST_TRUE((HasOut2OsFn_c<Printable, std::ostream>));
	TEST_FALSE((HasOut2OsFn_c<int, std::ostream>));

	// Test operator<< integration
	Printable p{42};
	std::ostringstream oss;
	oss << p;
	TEST_STR_EQ("Printable(42)", oss.str().c_str());
})

template<class T>
struct Links {
	T *prev_;
	T *next_;
};

struct DX : public Dummy, Links<DX> {

};

TEST_FN(mulDefs, MixIn, eMulUtContinueOnFail, {
	using DummyD2 = MixIn<Dummy, NoLock, Ninty2>;
	DummyD2 x{101};
	TEST_EQ(101, x.nx_);
	TEST_EQ(92, x.na_);
})

struct Act1 {
	int &pN_;

	Act1(int &px) : pN_{px}
	{}

	void inc() {
		++pN_;
	}

	void add(int n) {
		pN_ += n;
	}

	void dec() {
		--pN_;
	}
};

struct Act2 {
	int &pN_;

	Act2(int &px) : pN_{px}
	{}

	void inc() {
		pN_ += 2;
	}

	void add(int n) {
		pN_ += n + 1;
	}

	void dec() {
		--pN_;
	}
};

// Test code generation.
MUL_DEF_DUAL_ACTOR(DAct, inc, add, dec);

TEST_FN(mulDefs, DualAct, eMulUtContinueOnFail, {
	int n = 3;
	DAct<Act1, Act2> dx{n};
	dx.inc();
	TEST_EQ(3 + 1 + 2, n);
	dx.add(2);
	TEST_EQ(6 + 2 + 3, n);
	dx.dec();
	TEST_EQ(9, n);
	dx.add(2);
})

typedef struct One {
	int n;
} One_t;

TEST_FN(DeletablePtr, ops, eMulUtContinueOnFail, {
	One_t *px = (One_t*)malloc(sizeof(One_t));
	px->n = 280;
	mul::DeletablePtr<One_t> dx{px};
	TEST_NE(nullptr, dx.get());
	TEST_EQ(280, dx->n);

	mul::DeletablePtr<One_t> dy{std::move(dx)};
	TEST_EQ(nullptr, dx.get());
	TEST_NE(nullptr, dy.get());
	TEST_EQ(280, dy->n);
})
