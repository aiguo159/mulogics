/*
@file type_list_unit.cpp

*/

#include "mul/base/type_list.hpp"

#include "mul/base/unit.h"

struct DummyCntr {
	int n1;
	int n2;
	double dx;
};

struct TypesC1 {
	enum class TypeId {
		Int,
		dummy,
		dbl,
		ch
	};

	static constexpr const int TYPE_CNT = 4;

	template<TypeId id>
	struct TypeMap {
		typedef void type;
	};

	MUL_DCL_TYPELIST_STATICS(TypesC1)
};

MUL_DEF_TYPELIST_TYPE(TypesC1, Int, int);
MUL_DEF_TYPELIST_TYPE(TypesC1, dummy, DummyCntr);
MUL_DEF_TYPELIST_TYPE(TypesC1, dbl, double);
MUL_DEF_TYPELIST_TYPE(TypesC1, ch, char);

MUL_DEF_TYPELIST_STATICS(TypesC1);

// Or, to define a TypeList with nothing else:
struct TypesC2 {
	MUL_MK_TYPELIST(TypesC2, 4, Int, dummy, dbl, ch)
};

// Or, even easier:
//MUL_DEF_TYPELIST(TypesC2, 4, INT, DCNTR, DOUBLE, CHAR);

MUL_DEF_TYPELIST_TYPE(TypesC2, Int, int);
MUL_DEF_TYPELIST_TYPE(TypesC2, dummy, DummyCntr);
MUL_DEF_TYPELIST_TYPE(TypesC2, dbl, double);
MUL_DEF_TYPELIST_TYPE(TypesC2, ch, char);

MUL_DEF_TYPELIST_STATICS(TypesC2);


TEST_FN(TypeList, all, eMulUtContinueOnFail, {
	TEST_EQ(sizeof(int),
			TypesC1::type_size((unsigned int)(TypesC1::TypeId::Int)));
	TEST_EQ(sizeof(double),
			TypesC1::type_size((unsigned int)(TypesC1::TypeId::dbl)));
	TEST_EQ(sizeof(char),
			TypesC1::type_size((unsigned int)(TypesC1::TypeId::ch)));
	TEST_EQ(sizeof(DummyCntr),
			TypesC1::type_size((unsigned int)(TypesC1::TypeId::dummy)));
	TEST_EQ(sizeof(int), TypesC1::type_size<TypesC1::TypeId::Int>());
	TEST_EQ(sizeof(double), TypesC1::type_size<TypesC1::TypeId::dbl>());
	TEST_EQ(sizeof(char), TypesC1::type_size<TypesC1::TypeId::ch>());
	TEST_EQ(sizeof(DummyCntr), TypesC1::type_size<TypesC1::TypeId::dummy>());

	unsigned int tx[4]{0};
	mul::_type_list::_calculate_offset<
			TypesC1, unsigned int, 0, true, true, true, true>(12, tx);
	TEST_EQ(12, tx[0]);
	TEST_EQ(12 + sizeof(int), tx[1]);
	TEST_EQ(12 + sizeof(int) + sizeof(DummyCntr), tx[2]);
	TEST_EQ(12 + sizeof(int) + sizeof(DummyCntr) + sizeof(double), tx[3]);

	mul::_type_list::_calculate_offset<
			TypesC1, unsigned int, 0, false, true, false, true>(12, tx);
	TEST_EQ(0, tx[0]);
	TEST_EQ(12, tx[1]);
	TEST_EQ(0, tx[2]);
	TEST_EQ(12 + sizeof(DummyCntr), tx[3]);

	//TEST_EQ(sizeof(int) + sizeof(DummyCntr) + sizeof(double) + sizeof(char), mul::types_bytes_req<TypesC1, true, true, true, true>());
	unsigned int sz = mul::types_bytes_req<TypesC1, true, true, true, true>();
	TEST_EQ(sizeof(int) + sizeof(DummyCntr) + sizeof(double) + sizeof(char),
			sz);

	sz = mul::types_bytes_req<TypesC1, true, false, true, true>();
	TEST_EQ(sizeof(int) + 0 + sizeof(double) + sizeof(char), sz);

	sz = mul::types_bytes_req<TypesC1, true, false, true, false>();
	TEST_EQ(sizeof(int) + 0 + sizeof(double) + 0, sz);

	sz = mul::types_bytes_req<TypesC1, false, true, false, true>();
	TEST_EQ(0 + sizeof(DummyCntr) + 0 + sizeof(char), sz);

	//TypesC1::TypeMap<TypesC1::TypeId::Int>::type n3 = 101;
	MUL_TPLIST_TYPE(TypesC1, Int) n3 = 101;
	TypesC1::construct<TypesC1::TypeId::Int>(&n3, 332);
	TEST_EQ(332, n3);
})
