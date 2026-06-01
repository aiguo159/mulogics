/*
@file enx_unit.cpp

*/

#include "mul/base/enx.hpp"

#include <cstdint>

#include "mul/base/unit.h"

using namespace mul;
/*using mul::int_;
using mul::uint_;
using mul::to_int;
using mul::enx_has;
*/
using namespace std;

enum class EnX {
	ex0 = 0,
	ex1,
	ex3 = 3
};

TEST_FN(enx, en2int, eMulUtContinueOnFail, {
	TEST_EQ(0, int_<EnX>(EnX::ex0));
	TEST_EQ(1, int_(EnX::ex1));
	TEST_EQ(3, int_(EnX::ex3));
	TEST_EQ(0, uint_(EnX::ex0));
	TEST_EQ(1, uint_(EnX::ex1));
	TEST_EQ(3, uint_(EnX::ex3));
	TEST_EQ(0, to_int<int64_t>(EnX::ex0));
	TEST_EQ(1, to_int<uint32_t>(EnX::ex1));
	TEST_EQ(3, to_int<uint16_t>(EnX::ex3));

	auto ex = EnX::ex1;
	TEST_EQ(1, uint_(ex));
	TEST_EQ(1, int_(ex));
	TEST_EQ(1, to_int<uint32_t>(ex));
})

static constexpr const char *enXNames[] =
	{"ex0", "ex1", kcs::g_psEnUndef, "ex3"};

MUL_DEF_EN_CSTR_FN(EnX, enXNames, sizeof(enXNames)/sizeof(char*))

TEST_FN(enx, en2cstr, eMulUtContinueOnFail, {
	TEST_STR_EQ(enXNames[0], to_cstr(EnX::ex0));
	TEST_STR_EQ(enXNames[1], to_cstr(EnX::ex1));
	TEST_STR_EQ(enXNames[2], to_cstr((EnX)(2)));
	TEST_STR_EQ(enXNames[3], to_cstr(EnX::ex3));
	TEST_STR_EQ(kcs::g_psEnUndef, to_cstr((EnX)(4)));
	TEST_STR_EQ(kcs::g_psEnUndef, to_cstr((EnX)(8)));
})

namespace mxx {
MUL_DEF_NAMED_ENUM(En3, enA, enB, enC);
MUL_DEF_NAMED_EN_CLS(EnC3, enA, enB, enC);
}

namespace mul {
MUL_DEF_ENX_ENUM(En3, enA, enB, enC);
MUL_DEF_ENX_EN_CLS(EnXc3, enA, enB, enC);
}

namespace mux {
MUL_DEF_ENX_EN_CLS(EnX3, xxA, xxB, xxC);

MUL_DEF_EN_INT_CMP_OPS(EnX3);
}

template <class En_t>
void en3_names()
{
	TEST_STR_EQ("enA", to_cstr(En_t::enA));
	TEST_STR_EQ("enB", to_cstr(En_t::enB));
	TEST_STR_EQ("enC", to_cstr(En_t::enC));
	TEST_STR_EQ(kcs::g_psEnUndef, to_cstr((En_t)(5)));

	int n = 8;
	TEST_STR_EQ(kcs::g_psEnUndef, to_cstr((En_t)(n)));
}

template <class En_t>
void en3_str_v()
{
	TEST_STR_EQ("enA", to_str_v(En_t::enA).data());
	TEST_STR_EQ("enB", to_str_v(En_t::enB).data());
	TEST_STR_EQ("enC", to_str_v(En_t::enC).data());
	TEST_STR_EQ(kcs::g_psEnUndef, to_str_v((En_t)(5)).data());

	int n = 8;
	TEST_STR_EQ(kcs::g_psEnUndef, to_str_v((En_t)(n)).data());
}

template <class En_t>
void en3_has()
{
	TEST_TRUE(enx_has(En_t::enA));
	TEST_TRUE(enx_has(En_t::enB));
	TEST_TRUE(enx_has(En_t::enC));
	TEST_FALSE(enx_has((En_t)(5)));
	int n = 8;
	TEST_FALSE(enx_has((En_t)(n)));

	TEST_TRUE(enx_has<En_t>(0));
	TEST_TRUE(enx_has<En_t>(1));
	TEST_TRUE(enx_has<En_t>(2));
	TEST_FALSE(enx_has<En_t>(3));
	TEST_FALSE(enx_has<En_t>(n));
}

TEST_FN(enx, EnhancedEnum, eMulUtContinueOnFail, {
	en3_names<mxx::En3>();
	en3_names<mxx::EnC3>();
	en3_names<mul::En3>();
	en3_names<mul::EnXc3>();
	en3_str_v<mxx::En3>();
	en3_str_v<mxx::EnC3>();
	en3_str_v<mul::En3>();
	en3_str_v<mul::EnXc3>();

	en3_has<mul::EnXc3>();
	en3_has<mul::En3>();

	TEST_STR_EQ("xxA", to_cstr(mux::EnX3::xxA));
	TEST_TRUE(enx_has(mux::EnX3::xxA));
	TEST_TRUE(enx_has<mux::EnX3>(0));
	TEST_FALSE(enx_has<mux::EnX3>(3));
	TEST_FALSE(enx_has<mux::EnX3>(7));
})

TEST_FN(enx, IntCmp, eMulUtContinueOnFail, {
	mux::EnX3 x{mux::EnX3::xxB};
	int v = int_(x);
	TEST_TRUE(x == v);
	TEST_FALSE(x != v);
	TEST_TRUE(x > v - 1);
	TEST_TRUE(x < v + 1);
	TEST_TRUE(x >= v - 1);
	TEST_TRUE(x <= v + 1);
	TEST_TRUE(x >= v);
	TEST_TRUE(x <= v);
	TEST_EQ(x <=> v, std::strong_ordering::equal);
	TEST_EQ(x <=> v + 2, std::strong_ordering::less);
	TEST_EQ(x <=> v - 1, std::strong_ordering::greater);

	TEST_TRUE(v == x);
	TEST_FALSE(v != x);
	TEST_TRUE(v + 1 > x);
	TEST_TRUE(v - 1 < x);
	TEST_TRUE(v + 1 >= x);
	TEST_TRUE(v - 1 <= x);
	TEST_TRUE(v >= x);
	TEST_TRUE(v <= x);
	TEST_EQ(v <=> x, std::strong_ordering::equal);
	TEST_EQ(v - 1 <=> x, std::strong_ordering::less);
	TEST_EQ(v + 2 <=> x, std::strong_ordering::greater);
})

enum class Skip2 { enA=0, enB=1, enC=4 };
MUL_DEF_EN_HAS_FN(Skip2, enA, enB, enC)

TEST_FN(enx, Skipped, eMulUtContinueOnFail, {
	TEST_TRUE(enx_has(Skip2::enA));
	TEST_TRUE(enx_has(Skip2::enB));
	TEST_TRUE(enx_has(Skip2::enC));
	TEST_TRUE(enx_has<Skip2>(0));
	TEST_TRUE(enx_has<Skip2>(1));
	TEST_TRUE(enx_has<Skip2>(4));
	TEST_FALSE(enx_has<Skip2>(2));
	TEST_FALSE(enx_has<Skip2>(3));
	TEST_FALSE(enx_has<Skip2>(7));
	TEST_FALSE(enx_has((Skip2)2));
	TEST_FALSE(enx_has((Skip2)3));
	TEST_FALSE(enx_has((Skip2)5));
})


enum class Skip0 { enA=2, enB=1, enC=4 };
MUL_DEF_EN_HAS_FN(Skip0, enA, enB, enC)

TEST_FN(enx, i2en, eMulUtContinueOnFail, {
	using mul::En3;
	using mul::i2en;
	using mul::en_opt;
	TEST_EQ(En3::enA, i2en<En3>(0));
	TEST_EQ(Skip2::enB, i2en<Skip2>(1));

	auto r1 = en_opt<En3>(0);
	TEST_EQ(En3::enA, *r1);
	TEST_TRUE(!en_opt<En3>(3));
	auto r2 = en_opt<Skip2>(1);
	TEST_EQ(Skip2::enB, *r2);
	r2 = en_opt<Skip2>(0);
	TEST_EQ(Skip2::enA, *r2);
	TEST_TRUE(!en_opt<Skip2>(2));
	TEST_TRUE(!en_opt<Skip2>(3));
	TEST_TRUE(!en_opt<Skip2>(7));

	auto r3 = en_opt<Skip0>(1);
	TEST_EQ(Skip0::enB, *r3);
	TEST_TRUE(!en_opt<Skip0>(0));
	TEST_TRUE(!en_opt<Skip0>(3));

	int n = 2;
	r3 = en_opt<Skip0>(n);
	TEST_EQ(Skip0::enA, *r3);
	n = 0;
	TEST_TRUE(!en_opt<Skip0>(n));
})

MUL_DEF_EN_BITOPS_(Skip0)

TEST_FN(enx, BitOps, eMulUtContinueOnFail, {
	TEST_EQ(0, Skip0::enA & Skip0::enB);
	TEST_TRUE(Skip0::enA | 0);
	TEST_TRUE(0 | Skip0::enA);
	TEST_TRUE(Skip0::enA & Skip0::enA);
	TEST_FALSE(Skip0::enC & Skip0::enB);

	auto flags = Skip0::enA | Skip0::enB;
	TEST_TRUE(Skip0::enA & flags);
	TEST_TRUE(Skip0::enB & flags);
	TEST_FALSE(Skip0::enC & flags);
	TEST_TRUE(Skip0::enB | flags);
	TEST_TRUE(Skip0::enC | flags);
	TEST_EQ(uint_(Skip0::enA) | uint_(Skip0::enB), flags);
	TEST_EQ((uint_(Skip0::enA) | uint_(Skip0::enB) | uint_(Skip0::enC)),
			flags | Skip0::enC);
	flags |= Skip0::enC;
	TEST_EQ(uint_(Skip0::enC), flags & Skip0::enC);
	TEST_TRUE(Skip0::enA & flags);
	TEST_TRUE(Skip0::enB & flags);
	TEST_TRUE(Skip0::enC & flags);
	TEST_TRUE(Skip0::enB | flags);
	TEST_TRUE(Skip0::enC | flags);

	flags = 0;
	flags |= Skip0::enA;
	TEST_EQ(uint_(Skip0::enA), flags);
	flags |= Skip0::enB;
	TEST_EQ(uint_(Skip0::enA) | uint_(Skip0::enB), flags);

	flags &= Skip0::enB;
	TEST_EQ(uint_(Skip0::enB), flags);
	flags &= Skip0::enA;
	TEST_EQ(0, flags);

	auto xorFlags = Skip0::enA ^ Skip0::enB;
	TEST_EQ(uint_(Skip0::enA) ^ uint_(Skip0::enB), xorFlags);
	TEST_EQ((uint_(Skip0::enA) ^ uint_(Skip0::enB) ^ uint_(Skip0::enC)),
			(xorFlags ^ Skip0::enC));

	auto xorFlags2 = uint_(Skip0::enA);
	xorFlags2 ^= Skip0::enA;
	TEST_EQ(0u, xorFlags2);

	auto mask = ~Skip0::enA;
	TEST_EQ(~uint_(Skip0::enA), mask);
	TEST_EQ(0u, mask & Skip0::enA);
})
