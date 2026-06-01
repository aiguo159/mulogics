/*
@file error_unit.cpp

*/

#include <iostream>
#include <sstream>
#include <type_traits>

#include "mul/base/alloc_observer.hpp"
#include "mul/base/error.hpp"
#include "mul/base/unit.h"

using namespace mul;

template<typename T>
using TestBlkObsAlloc = ObservedAllocator<T, BlkUseCount<>>;

TEST_FN(mulError, basics, eMulUtContinueOnFail, {
	static StaticStrErrMssg<"mul"> sgm{"an error"};

	TEST_EQ(&sgm, sgm.clone());
	// no effect
	sgm.del_self();

	Error err{92, &sgm};
	TEST_EQ(92, err.code());
	TEST_EQ(&sgm, err.details());
	TEST_STR_EQ("mul", err.e_cat());
	TEST_STR_EQ("an error", err.message().c_str());
	TEST_TRUE(err.failed());
	TEST_TRUE(err);

	// @todo: use custom allocator and check for memory counting.
	/*typename BlkUseCount<>::Cntr_t v_cnt;
	BlkUseCount<> bu{&v_cnt};
	using Alloc_t =
	*/

	auto *sm2 = DynaStrErrMssg<"mul">::mk("some");
	auto *sm3 = sm2->clone();
	TEST_NE(sm2, sm3);
	TEST_STR_EQ("mul", sm2->e_cat());
	TEST_STR_EQ("some", sm2->e_mssg_or_null(1));
	TEST_STR_EQ("mul", sm3->e_cat());
	TEST_STR_EQ("some", sm3->e_mssg_or_null(1));
	//std::cout << sm3->e_cat() << ", " << sm3->e_mssg_or_null(1)
	//		<< "; " << sizeof(*sm2) << "\n";

	Error e2{1, sm2}; // takes ownership of sm2.
	TEST_EQ(sm2, e2.details());
	TEST_STR_EQ("mul", e2.e_cat());
	TEST_STR_EQ("some", e2.message().c_str());
	TEST_TRUE(e2.failed());
	TEST_TRUE(e2);

	sm3->del_self();

	Error e3;
	TEST_FALSE(e3.failed());
	TEST_FALSE(e3);

	std::cout << err << "\n" << e2 << "\n" << e3 << "\n";
})

TEST_FN(mulError, coloErr, eMulUtContinueOnFail, {
	ColoError<ColoStrErrMssg<"mul">> ex{280, "test error"};
	TEST_EQ(280, ex.code());
	TEST_STR_EQ("mul", ex.e_cat());
	TEST_STR_EQ("test error", ex.message().c_str());
	TEST_TRUE(ex.failed());
	TEST_TRUE(ex);

	Error e2;
	ex.copy_to(&e2);
	TEST_EQ(280, e2.code());
	TEST_STR_EQ("mul", e2.e_cat());
	TEST_STR_EQ("test error", e2.message().c_str());
	TEST_TRUE(e2.failed());
	TEST_TRUE(e2);

	ColoStrErrMssg<"mul"> d1;

	StrErrMssg<"test"> te1{"err"};
	// It is safe to do so.
	te1.del_self();

	auto *te2 = StrErrMssg<"test", true>::mk("err");
	te2->del_self();
	// The following shall fail to compile:
	//auto *te3 = new StrErrMssg<"test">{"err"};
})

TEST_FN(mulError, coloStrErrMssgCloneToDyna, eMulUtContinueOnFail, {
	typename BlkUseCount<>::Cntr_t blkCnt{};
	BlkUseCount<> obs{&blkCnt};
	using DynaErr_t = DynaStrErrMssg<"allocClone", TestBlkObsAlloc>;
	using ColoErr_t = ColoStrErrMssg<"allocClone", TestBlkObsAlloc>;

	ColoErr_t src{std::allocator_arg, "from colo", obs};
	static_assert(std::is_same_v<decltype(src.clone()), DynaErr_t*>);

	TEST_EQ(0, obs.cnt());
	auto *heap = src.clone();
	TEST_TRUE(heap != nullptr);
	TEST_NE(static_cast<const void*>(&src), static_cast<const void*>(heap));
	TEST_STR_EQ("allocClone", heap->e_cat());
	TEST_STR_EQ("from colo", heap->e_mssg_or_null(1));
	TEST_EQ(1, obs.cnt());
	heap->del_self();
	TEST_EQ(0, obs.cnt());

	ColoError<ColoErr_t> errSrc{73, std::allocator_arg, "copied", obs};
	Error err;
	errSrc.copy_to(&err);
	TEST_EQ(73, err.code());
	TEST_STR_EQ("allocClone", err.e_cat());
	TEST_STR_EQ("copied", err.message().c_str());
	TEST_EQ(1, obs.cnt());
	err.clr();
	TEST_EQ(0, obs.cnt());
})

TEST_FN(mulError, staticCstrErrMssg, eMulUtContinueOnFail, {
	static StaticCstrErrMssg<"cstrCat"> sgm{"uninitialized"};

	TEST_EQ(&sgm, sgm.clone());
	sgm.del_self();

	TEST_STR_EQ("cstrCat", sgm.e_cat());
	TEST_STR_EQ("uninitialized", sgm.e_mssg_or_null(0));
	TEST_STR_EQ("uninitialized", sgm.message(0).c_str());

	Error err{9, &sgm};
	TEST_EQ(9, err.code());
	TEST_STR_EQ("cstrCat", err.e_cat());
	TEST_STR_EQ("uninitialized", err.message().c_str());
	TEST_EQ(&sgm, err.details());
})

TEST_FN(mulError, comparison, eMulUtContinueOnFail, {
	// Test equality with same code and no details.
	Error e1;
	Error e2;
	TEST_TRUE(e1 == e2);
	TEST_FALSE(e1 != e2);

	// Test equality with different codes.
	static StaticStrErrMssg<"test"> sgm1{"error1"};
	Error e3{1, &sgm1};
	Error e4{2, &sgm1};
	TEST_FALSE(e3 == e4);
	TEST_TRUE(e3 != e4);

	// Test equality with same code and same category.
	static StaticStrErrMssg<"cat1"> sgmA{"msgA"};
	static StaticStrErrMssg<"cat1"> sgmB{"msgB"};
	Error e5{10, &sgmA};
	Error e6{10, &sgmB};
	TEST_TRUE(e5 == e6);  // Same code, same category.

	// Test equality with same code but different category.
	static StaticStrErrMssg<"cat2"> sgmC{"msgC"};
	Error e7{10, &sgmC};
	TEST_FALSE(e5 == e7);  // Same code, different category.

	// Test three-way comparison.
	TEST_TRUE((e1 <=> e2) == std::strong_ordering::equal);
	TEST_TRUE((e3 <=> e4) == std::strong_ordering::less);    // 1 < 2
	TEST_TRUE((e4 <=> e3) == std::strong_ordering::greater); // 2 > 1

	// Test comparison operators derived from <=>.
	TEST_TRUE(e3 < e4);
	TEST_TRUE(e4 > e3);
	TEST_TRUE(e3 <= e4);
	TEST_TRUE(e4 >= e3);
	TEST_TRUE(e1 <= e2);
	TEST_TRUE(e1 >= e2);
})

TEST_FN(mulError, hashFunction, eMulUtContinueOnFail, {
	// Test hash_value function.
	Error e1;
	Error e2;
	TEST_EQ(hash_value(e1), hash_value(e2));

	static StaticStrErrMssg<"cat1"> sgm1{"msg1"};
	static StaticStrErrMssg<"cat1"> sgm2{"msg2"};
	Error e3{10, &sgm1};
	Error e4{10, &sgm2};
	TEST_EQ(hash_value(e3), hash_value(e4));  // Same code and category.

	static StaticStrErrMssg<"cat2"> sgm3{"msg3"};
	Error e5{10, &sgm3};
	TEST_NE(hash_value(e3), hash_value(e5));  // Same code, different category.

	Error e6{20, &sgm1};
	TEST_NE(hash_value(e3), hash_value(e6));  // Different code.

	// Test std::hash specialization.
	std::hash<Error> hasher;
	TEST_EQ(hasher(e1), hasher(e2));
	TEST_EQ(hasher(e3), hasher(e4));
	TEST_NE(hasher(e3), hasher(e5));
})

TEST_FN(mulColoError, comparison, eMulUtContinueOnFail, {
	using ColoErr_t = ColoError<ColoStrErrMssg<"testCat">>;

	// Test equality with same code (same category by type).
	ColoErr_t e1{10, "msg1"};
	ColoErr_t e2{10, "msg2"};
	TEST_TRUE(e1 == e2);  // Same code, same category.
	TEST_FALSE(e1 != e2);

	// Test inequality with different codes.
	ColoErr_t e3{10, "msg"};
	ColoErr_t e4{20, "msg"};
	TEST_FALSE(e3 == e4);
	TEST_TRUE(e3 != e4);

	// Test three-way comparison.
	TEST_TRUE((e1 <=> e2) == std::strong_ordering::equal);
	TEST_TRUE((e3 <=> e4) == std::strong_ordering::less);    // 10 < 20
	TEST_TRUE((e4 <=> e3) == std::strong_ordering::greater); // 20 > 10

	// Test comparison operators.
	TEST_TRUE(e3 < e4);
	TEST_TRUE(e4 > e3);
	TEST_TRUE(e3 <= e4);
	TEST_TRUE(e4 >= e3);
	TEST_TRUE(e1 <= e2);
	TEST_TRUE(e1 >= e2);

	// Test comparison between different categories.
	using ColoErr2_t = ColoError<ColoStrErrMssg<"anotherCat">>;
	ColoErr2_t e5{10, "msg"};
	// Can't directly compare different ColoError types with ==,
	// but we can verify hash values differ.
	TEST_NE(hash_value(e1), hash_value(e5));
})

TEST_FN(mulColoError, hashFunction, eMulUtContinueOnFail, {
	using ColoErr_t = ColoError<ColoStrErrMssg<"hashCat">>;

	ColoErr_t e1{10, "msg1"};
	ColoErr_t e2{10, "msg2"};
	TEST_EQ(hash_value(e1), hash_value(e2));  // Same code and category.

	ColoErr_t e3{20, "msg"};
	TEST_NE(hash_value(e1), hash_value(e3));  // Different code.

	// Test std::hash specialization.
	std::hash<ColoErr_t> hasher;
	TEST_EQ(hasher(e1), hasher(e2));
	TEST_NE(hasher(e1), hasher(e3));
})

TEST_FN(mulError, copyAndMove, eMulUtContinueOnFail, {
	// Test copy constructor.
	auto *sm1 = DynaStrErrMssg<"copyTest">::mk("original");
	Error e1{42, sm1};
	Error e2{e1};  // Copy ctor.
	TEST_EQ(e1.code(), e2.code());
	TEST_STR_EQ(e1.e_cat(), e2.e_cat());
	TEST_STR_EQ(e1.message().c_str(), e2.message().c_str());
	TEST_NE(e1.details(), e2.details());  // Should be cloned, not same ptr.

	// Test move constructor.
	Error e3{std::move(e2)};
	TEST_EQ(42, e3.code());
	TEST_STR_EQ("copyTest", e3.e_cat());
	TEST_EQ(nullptr, e2.details());  // Moved-from should be null.

	// Test copy assignment.
	Error e4;
	e4 = e1;
	TEST_EQ(e1.code(), e4.code());
	TEST_STR_EQ(e1.e_cat(), e4.e_cat());
	TEST_NE(e1.details(), e4.details());

	// Test move assignment.
	Error e5;
	auto *detailsPtr = e4.details();
	e5 = std::move(e4);
	TEST_EQ(42, e5.code());
	TEST_EQ(detailsPtr, e5.details());  // Should take ownership.
	TEST_EQ(nullptr, e4.details());

	// Test self-assignment (copy).
	Error e6{100, DynaStrErrMssg<"self">::mk("test")};
	e6 = e6;
	TEST_EQ(100, e6.code());
	TEST_STR_EQ("self", e6.e_cat());

	// Test self-assignment (move) - use pointer to avoid -Wself-move warning.
	Error *pe6 = &e6;
	e6 = std::move(*pe6);
	TEST_EQ(100, e6.code());
})

TEST_FN(mulError, copyFromColoStrErrMssgDetails, eMulUtContinueOnFail, {
	ColoError<ColoStrErrMssg<"copyFromColo">> ce{17, "colo message"};
	Error e1;
	ce.copy_to(&e1);
	TEST_EQ(17, e1.code());
	TEST_STR_EQ("copyFromColo", e1.e_cat());
	TEST_STR_EQ("colo message", e1.message().c_str());

	Error e2 = e1;
	TEST_EQ(17, e2.code());
	TEST_STR_EQ("copyFromColo", e2.e_cat());
	TEST_STR_EQ("colo message", e2.message().c_str());
	TEST_NE(e1.details(), e2.details());

	auto *d1 = dynamic_cast<DynaStrErrMssg<"copyFromColo">*>(e1.details());
	auto *d2 = dynamic_cast<DynaStrErrMssg<"copyFromColo">*>(e2.details());
	TEST_TRUE(d1 != nullptr);
	TEST_TRUE(d2 != nullptr);
	TEST_STR_EQ("colo message", d2->e_mssg_or_null(17));
})

TEST_FN(mulError, assignAndClear, eMulUtContinueOnFail, {
	Error e1;
	TEST_FALSE(e1.failed());

	// Test assign().
	e1.assign(99, DynaStrErrMssg<"assigned">::mk("new error"));
	TEST_EQ(99, e1.code());
	TEST_STR_EQ("assigned", e1.e_cat());
	TEST_STR_EQ("new error", e1.message().c_str());
	TEST_TRUE(e1.failed());

	// Test clr() - clears both code and details.
	e1.clr();
	TEST_EQ(0, e1.code());
	TEST_FALSE(e1.failed());
	TEST_EQ(nullptr, e1.details());
	TEST_STR_EQ("none", e1.e_cat());
	TEST_STR_EQ("none", e1.message().c_str());
})

TEST_FN(mulError, assignWithSameDetailsPointer, eMulUtContinueOnFail, {
	typename BlkUseCount<>::Cntr_t blkCnt{};
	BlkUseCount<> obs{&blkCnt};
	using ObsDynaErr_t = DynaStrErrMssg<"assignSame", TestBlkObsAlloc>;

	auto* details = ObsDynaErr_t::mk(std::allocator_arg, "same ptr", obs);
	TEST_TRUE(details != nullptr);
	TEST_EQ(1, obs.cnt());

	Error e{11, details};
	e.assign(12, details);

	TEST_EQ(12, e.code());
	TEST_EQ(details, e.details());
	TEST_STR_EQ("assignSame", e.e_cat());
	TEST_STR_EQ("same ptr", e.message().c_str());
	TEST_EQ(1, obs.cnt());

	e.clr();
	TEST_EQ(0, obs.cnt());
	TEST_EQ(nullptr, e.details());
})

TEST_FN(mulError, noexceptPolicyContracts, eMulUtContinueOnFail, {
	using DynaErr_t = DynaStrErrMssg<"noexceptPolicy">;
	using ColoMsg_t = ColoStrErrMssg<"noexceptPolicy">;
	using ColoErr_t = ColoError<ColoMsg_t>;

	static_assert(!std::is_nothrow_copy_constructible_v<Error>);
	static_assert(!std::is_nothrow_copy_assignable_v<Error>);
	static_assert(!std::is_nothrow_copy_constructible_v<ColoErr_t>);
	static_assert(!std::is_nothrow_copy_assignable_v<ColoErr_t>);
	static_assert(!std::is_nothrow_constructible_v<ColoMsg_t,
			const std::string&>);
	static_assert(!noexcept(
			std::declval<ColoErr_t&>().copy_to(std::declval<Error*>())));
	static_assert(!std::is_nothrow_constructible_v<ColoErr_t,
			int, const char*>);
	static_assert(!noexcept(
			std::declval<ColoErr_t&>().assign(
					1, std::declval<const ColoMsg_t&>())));
	static_assert(!noexcept(std::declval<DynaErr_t&>().clone()));

	TEST_TRUE(true);
})

TEST_FN(mulError, valueAndMessage, eMulUtContinueOnFail, {
	static StaticStrErrMssg<"valMsg"> sgm{"test message"};
	Error e1{123, &sgm};

	// Test value() - alias for code().
	TEST_EQ(e1.code(), e1.value());
	TEST_EQ(123, e1.value());

	// Test message() - returns std::string.
	std::string msg = e1.message();
	TEST_STR_EQ("test message", msg.c_str());

	// Test ErrDetails::message(int).
	std::string detailMsg = sgm.message(0);
	TEST_STR_EQ("test message", detailMsg.c_str());

	// Test with no details.
	Error e2;
	TEST_STR_EQ("none", e2.message().c_str());
})

TEST_FN(mulError, streamOutput, eMulUtContinueOnFail, {
	static StaticStrErrMssg<"stream"> sgm{"stream test"};
	Error e1{42, &sgm};

	std::ostringstream oss;
	oss << e1;
	std::string output = oss.str();
	// Output should be "stream test (stream: 42)".
	TEST_TRUE(output.find("42") != std::string::npos);
	TEST_TRUE(output.find("stream test") != std::string::npos);
	TEST_TRUE(output.find("stream:") != std::string::npos);
})

TEST_FN(mulColoError, copyAndMove, eMulUtContinueOnFail, {
	using ColoErr_t = ColoError<ColoStrErrMssg<"coloCopy">>;

	// Test copy constructor.
	ColoErr_t e1{42, "original"};
	ColoErr_t e2{e1};
	TEST_EQ(e1.code(), e2.code());
	TEST_STR_EQ(e1.e_cat(), e2.e_cat());
	TEST_STR_EQ(e1.message().c_str(), e2.message().c_str());

	// Test move constructor.
	ColoErr_t e3{std::move(e2)};
	TEST_EQ(42, e3.code());
	TEST_STR_EQ("coloCopy", e3.e_cat());

	// Test copy assignment.
	ColoErr_t e4;
	e4 = e1;
	TEST_EQ(e1.code(), e4.code());
	TEST_STR_EQ(e1.message().c_str(), e4.message().c_str());

	// Test move assignment.
	ColoErr_t e5;
	e5 = std::move(e4);
	TEST_EQ(42, e5.code());

	// Test self-assignment.
	e5 = e5;
	TEST_EQ(42, e5.code());
})

TEST_FN(mulColoError, assignAndClear, eMulUtContinueOnFail, {
	using ColoErr_t = ColoError<ColoStrErrMssg<"coloAssign">>;

	ColoErr_t e1;
	TEST_FALSE(e1.failed());
	TEST_EQ(0, e1.code());

	// Test assign() with lvalue.
	ColoStrErrMssg<"coloAssign"> details1{"assigned error"};
	e1.assign(77, details1);
	TEST_EQ(77, e1.code());
	TEST_STR_EQ("assigned error", e1.message().c_str());

	// Test assign() with rvalue.
	e1.assign(88, ColoStrErrMssg<"coloAssign">{"moved error"});
	TEST_EQ(88, e1.code());
	TEST_STR_EQ("moved error", e1.message().c_str());

	// Test clr().
	e1.clr();
	TEST_EQ(0, e1.code());
	TEST_FALSE(e1.failed());
})

TEST_FN(mulColoError, valueAndMessage, eMulUtContinueOnFail, {
	using ColoErr_t = ColoError<ColoStrErrMssg<"coloValMsg">>;

	ColoErr_t e1{456, "colo message"};

	// Test value().
	TEST_EQ(e1.code(), e1.value());
	TEST_EQ(456, e1.value());

	// Test message().
	std::string msg = e1.message();
	TEST_STR_EQ("colo message", msg.c_str());

	// Test details() accessors.
	const auto& constDetails = e1.details();
	TEST_STR_EQ("coloValMsg", constDetails.e_cat());

	auto& mutableDetails = e1.details();
	TEST_STR_EQ("colo message", mutableDetails.message(0).c_str());
})

TEST_FN(mulColoError, streamOutput, eMulUtContinueOnFail, {
	using ColoErr_t = ColoError<ColoStrErrMssg<"coloStream">>;

	ColoErr_t e1{99, "colo stream test"};

	std::ostringstream oss;
	oss << e1;
	std::string output = oss.str();
	// Output should be "colo stream test (coloStream: 99)".
	TEST_TRUE(output.find("99") != std::string::npos);
	TEST_TRUE(output.find("colo stream test") != std::string::npos);
	TEST_TRUE(output.find("coloStream:") != std::string::npos);
})

// ============================================================================
// Tests for Singleton Category Pattern
// ============================================================================

TEST_FN(mulErrCategory, singleton, eMulUtContinueOnFail, {
	// Same category type returns same instance.
	const auto& cat1 = ErrCategory<"testCat">::instance();
	const auto& cat2 = ErrCategory<"testCat">::instance();
	TEST_EQ(&cat1, &cat2);

	// Different category types return different instances.
	const auto& cat3 = ErrCategory<"otherCat">::instance();

	// Category name is correct.
	TEST_STR_EQ("testCat", cat1.name());
	TEST_STR_EQ("otherCat", cat3.name());

	// Same-type equality comparison.
	TEST_TRUE(cat1 == cat2);

	// Cross-type comparison via base class pointer
	// (for O(1) category comparison).
	const ErrCategoryId* id1 = &cat1;
	const ErrCategoryId* id2 = &cat2;
	const ErrCategoryId* id3 = &cat3;
	TEST_EQ(id1, id2);       // Same category - same pointer.
	TEST_NE(id1, id3);       // Different categories - different pointers.
})

TEST_FN(mulErrCategory, categoryIdInErrDetails, eMulUtContinueOnFail, {
	// StrErrMssgBase-derived classes provide category_id().
	static StaticStrErrMssg<"cat1"> details1{"error 1"};
	static StaticStrErrMssg<"cat1"> details2{"error 2"};  // Same category.
	static StaticStrErrMssg<"cat2"> details3{"error 3"};  // Different category.

	// category_id() returns the ErrCategory singleton pointer.
	const ErrCategoryId* id1 = details1.category_id();
	const ErrCategoryId* id2 = details2.category_id();
	const ErrCategoryId* id3 = details3.category_id();

	TEST_TRUE(id1 != nullptr);
	TEST_TRUE(id2 != nullptr);
	TEST_TRUE(id3 != nullptr);

	// Same category → same pointer (O(1) comparison).
	TEST_EQ(id1, id2);

	// Different category → different pointer.
	TEST_NE(id1, id3);

	// Verify Error comparison uses O(1) path.
	Error e1{1, details1.clone()};
	Error e2{1, details2.clone()};
	Error e3{1, details3.clone()};

	TEST_TRUE(e1 == e2);   // Same code, same category.
	TEST_FALSE(e1 == e3);  // Same code, different category.
})

TEST_FN(mulErrCategory, isSameCategoryHelpers, eMulUtContinueOnFail, {
	struct StrCatDetails : ErrDetails {
		const char* cat_;
		explicit StrCatDetails(const char* cat) : cat_{cat}
		{}

		PTR_PERM const char* e_cat() const noexcept override {
			return cat_;
		}

		std::string message(int ec) const override {
			(void)ec;
			return cat_;
		}

		void del_self() noexcept override {
		}

		PTR_PERM ErrDetails* clone() override {
			return this;
		}
	};

	static StaticStrErrMssg<"sc1"> d1{"x"};
	static StaticStrErrMssg<"sc1"> d2{"y"};
	static StaticStrErrMssg<"sc2"> d3{"z"};

	Error e1{1, &d1};
	Error e2{2, &d2};
	Error e3{3, &d3};
	Error e0;

	TEST_TRUE(is_same_category(e1, e2));
	TEST_FALSE(is_same_category(e1, e3));
	TEST_FALSE(is_same_category(e0, e1));
	TEST_TRUE(is_same_category(e0, e0));

	ColoError<ColoStrErrMssg<"sc1">> ce1{1, "msg"};
	ColoError<ColoStrErrMssg<"sc2">> ce2{1, "msg"};

	TEST_TRUE(is_same_category(e1, ce1));
	TEST_TRUE(is_same_category(ce1, e1));
	TEST_FALSE(is_same_category(e3, ce1));
	TEST_TRUE(is_same_category(ce1, ce1));
	TEST_FALSE(is_same_category(ce1, ce2));

	static const char alphaA[] = "alpha";
	static const char alphaB[] = "alpha";
	static const char beta[] = "beta";
	static StrCatDetails sd1{alphaA};
	static StrCatDetails sd2{alphaB};
	static StrCatDetails sd3{beta};

	Error sf1{10, &sd1};
	Error sf2{10, &sd2};
	Error sf3{10, &sd3};

	TEST_TRUE(sf1.details()->category_id() == nullptr);
	TEST_TRUE(sf2.details()->category_id() == nullptr);
	TEST_TRUE(is_same_category(sf1, sf2));
	TEST_FALSE(is_same_category(sf1, sf3));
	TEST_TRUE(sf1 == sf2);
	TEST_FALSE(sf1 == sf3);
})

// ============================================================================
// Tests for Enum-based Error Codes
// ============================================================================

// Define a test error enum.
enum class TestErr {
	Ok = 0,
	NotFound = 1,
	PermDenied = 2,
	Timeout = 3
};

// Mark it as an error enum.
template<>
struct mul::is_error_enum<TestErr> : std::true_type {};

// Provide message mapping.
template<>
struct mul::ErrEnumMssg<TestErr> {
	static constexpr const char* message(TestErr e) noexcept {
		switch (e) {
			case TestErr::Ok:        return "Success";
			case TestErr::NotFound:  return "Resource not found";
			case TestErr::PermDenied: return "Permission denied";
			case TestErr::Timeout:   return "Operation timed out";
			default:                 return "Unknown error";
		}
	}
	static constexpr const char* category() noexcept {
		return "TestApp";
	}
};

// Provide ErrEnumCategory for O(1) category comparison.
// The category string must match ErrEnumMssg<TestErr>::category().
inline constexpr mul::StrLiteral kTestErrCat{"TestApp"};
template<>
struct mul::ErrEnumCategory<TestErr> {
	static const mul::ErrCategoryId* get() noexcept {
		return &mul::ErrCategory<kTestErrCat>::instance();
	}
};

TEST_FN(mulEnumErr, basicUsage, eMulUtContinueOnFail, {
	// Create error from enum.
	Error err = mk_cat_error(TestErr::NotFound);

	TEST_EQ(1, err.code());
	TEST_STR_EQ("TestApp", err.e_cat());
	TEST_STR_EQ("Resource not found", err.message().c_str());
	TEST_TRUE(err.failed());

	// Different enum value.
	Error err2 = mk_cat_error(TestErr::Timeout);
	TEST_EQ(3, err2.code());
	TEST_STR_EQ("Operation timed out", err2.message().c_str());

	// Ok value.
	Error err3 = mk_cat_error(TestErr::Ok);
	TEST_EQ(0, err3.code());
	TEST_FALSE(err3.failed());
	TEST_STR_EQ("TestApp", err3.e_cat());
	TEST_STR_EQ("Success", err3.message().c_str());

	Error noErr;
	TEST_FALSE(err3 == noErr);
})

TEST_FN(mulEnumErr, enumDetails, eMulUtContinueOnFail, {
	// Direct usage of EnumErrDetails.
	// EnumErrDetails is now a singleton per type;
	// it looks up messages via e_mssg_or_null(code).
	EnumErrDetails<TestErr>* details = get_enum_err_details<TestErr>();

	TEST_STR_EQ("TestApp", details->e_cat());
	// e_mssg_or_null takes the code, not stored in details.
	TEST_STR_EQ("Permission denied",
			details->e_mssg_or_null(static_cast<int>(TestErr::PermDenied)));
	TEST_STR_EQ("Resource not found",
			details->e_mssg_or_null(static_cast<int>(TestErr::NotFound)));
})

TEST_FN(mulEnumErr, categoryId, eMulUtContinueOnFail, {
	// EnumErrDetails provides category_id()
	// when ErrEnumCategory is specialized.
	// Now there's one instance per type, not per value.
	EnumErrDetails<TestErr>* details = get_enum_err_details<TestErr>();

	const ErrCategoryId* id = details->category_id();

	// Should return non-null category id.
	TEST_TRUE(id != nullptr);

	// Verify it matches ErrCategory<"TestApp">::instance().
	TEST_EQ(id, &ErrCategory<kTestErrCat>::instance());

	// make_error() should produce errors with working category_id().
	Error e1 = mk_cat_error(TestErr::NotFound);
	Error e2 = mk_cat_error(TestErr::Timeout);

	// Same category → same category_id, and same details pointer.
	TEST_TRUE(e1.details() != nullptr);
	TEST_TRUE(e2.details() != nullptr);
	TEST_EQ(e1.details(), e2.details());  // Same singleton instance.
	TEST_EQ(e1.details()->category_id(), e2.details()->category_id());
})

// ============================================================================
// Tests for Category Equivalence
// ============================================================================

// Define another error enum for equivalence testing.
enum class NetworkErr {
	Ok = 0,
	ConnectionFailed = 1,
	Timeout = 2,
	NotFound = 3
};

template<>
struct mul::is_error_enum<NetworkErr> : std::true_type {};

template<>
struct mul::ErrEnumMssg<NetworkErr> {
	static constexpr const char* message(NetworkErr e) noexcept {
		switch (e) {
			case NetworkErr::Ok:              return "Success";
			case NetworkErr::ConnectionFailed: return "Connection failed";
			case NetworkErr::Timeout:         return "Network timeout";
			case NetworkErr::NotFound:        return "Resource not found";
			default:                          return "Unknown network error";
		}
	}
	static constexpr const char* category() noexcept {
		return "Network";
	}
};

// Provide ErrEnumCategory for O(1) category comparison.
inline constexpr mul::StrLiteral kNetworkErrCat{"Network"};
template<>
struct mul::ErrEnumCategory<NetworkErr> {
	static const mul::ErrCategoryId* get() noexcept {
		return &mul::ErrCategory<kNetworkErrCat>::instance();
	}
};

// Define equivalence between TestErr and NetworkErr.
template<>
struct mul::ErrEquivalent<TestErr, NetworkErr> {
	static bool equivalent(TestErr lhs, NetworkErr rhs) noexcept {
		// TestErr::NotFound <=> NetworkErr::NotFound
		if (lhs == TestErr::NotFound && rhs == NetworkErr::NotFound)
			return true;
		// TestErr::Timeout <=> NetworkErr::Timeout
		if (lhs == TestErr::Timeout && rhs == NetworkErr::Timeout)
			return true;
		return false;
	}
};

// Symmetric equivalence.
template<>
struct mul::ErrEquivalent<NetworkErr, TestErr> {
	static bool equivalent(NetworkErr lhs, TestErr rhs) noexcept {
		return ErrEquivalent<TestErr, NetworkErr>::equivalent(rhs, lhs);
	}
};

TEST_FN(mulErrEquivalent, sameType, eMulUtContinueOnFail, {
	// Same type equivalence is equality.
	TEST_TRUE(is_equivalent(TestErr::NotFound, TestErr::NotFound));
	TEST_FALSE(is_equivalent(TestErr::NotFound, TestErr::Timeout));
})

TEST_FN(mulErrEquivalent, crossType, eMulUtContinueOnFail, {
	// Cross-type equivalence via specialization.
	TEST_TRUE(is_equivalent(TestErr::NotFound, NetworkErr::NotFound));
	TEST_TRUE(is_equivalent(TestErr::Timeout, NetworkErr::Timeout));
	TEST_FALSE(is_equivalent(TestErr::NotFound, NetworkErr::Timeout));
	TEST_FALSE(is_equivalent(TestErr::PermDenied, NetworkErr::NotFound));

	// Symmetric.
	TEST_TRUE(is_equivalent(NetworkErr::NotFound, TestErr::NotFound));
	TEST_TRUE(is_equivalent(NetworkErr::Timeout, TestErr::Timeout));
})

TEST_FN(mulErrEquivalent, errorToEnum, eMulUtContinueOnFail, {
	// Check Error against enum value.
	Error err = mk_cat_error(TestErr::NotFound);
	TEST_TRUE(is_equivalent(err, TestErr::NotFound));
	TEST_FALSE(is_equivalent(err, TestErr::Timeout));

	// Different category won't match even with same code.
	Error netErr = mk_cat_error(NetworkErr::NotFound);
	TEST_TRUE(is_equivalent(netErr, NetworkErr::NotFound));
	TEST_FALSE(is_equivalent(netErr, TestErr::NotFound));  // Different category
})


// ============================================================================
// Tests for Error Category Macros
// ============================================================================

// Define an error category using the macros.
namespace errtest {
	MUL_DEF_ERR_ENUM(MacroTestErr, kNone, kError1, kError2, kError3)
}

MUL_DEF_ERR_CAT(CatMacroErr, "cat_macro", (kOk, kFail), ("Ok", "Failed"))

MUL_DEF_ERR_MSGS_NS(errtest, MacroTestErr, "macro_test",
	"Success", "First error", "Second error", "Third error")

using namespace errtest;

TEST_FN(mulErrMacro, basicUsage, eMulUtContinueOnFail, {
	// Verify enum values are sequential starting from 0.
	TEST_EQ(0, static_cast<int>(MacroTestErr::kNone));
	TEST_EQ(1, static_cast<int>(MacroTestErr::kError1));
	TEST_EQ(2, static_cast<int>(MacroTestErr::kError2));
	TEST_EQ(3, static_cast<int>(MacroTestErr::kError3));

	// Verify is_error_enum is true.
	TEST_TRUE(is_error_enum_v<MacroTestErr>);

	// Verify category name.
	TEST_STR_EQ("macro_test", ErrEnumMssg<MacroTestErr>::category());

	// Verify messages.
	TEST_STR_EQ("Success",
			ErrEnumMssg<MacroTestErr>::message(MacroTestErr::kNone));
	TEST_STR_EQ("First error",
			ErrEnumMssg<MacroTestErr>::message(MacroTestErr::kError1));
	TEST_STR_EQ("Second error",
			ErrEnumMssg<MacroTestErr>::message(MacroTestErr::kError2));
	TEST_STR_EQ("Third error",
			ErrEnumMssg<MacroTestErr>::message(MacroTestErr::kError3));
})

TEST_FN(mulErrMacro, categoryId, eMulUtContinueOnFail, {
	// Verify ErrEnumCategory is set up correctly.
	const ErrCategoryId* catId = ErrEnumCategory<MacroTestErr>::get();
	TEST_TRUE(catId != nullptr);

	// Verify it matches the generated StrLiteral constant.
	TEST_EQ(catId, &ErrCategory<::kMacroTestErrCat>::instance());
})

TEST_FN(mulErrMacro, makeError, eMulUtContinueOnFail, {
	// Create error using make_error.
	Error err = mk_cat_error(MacroTestErr::kError2);

	TEST_EQ(2, err.code());
	TEST_STR_EQ("macro_test", err.e_cat());
	TEST_STR_EQ("Second error", err.message().c_str());
	TEST_TRUE(err.failed());
})

TEST_FN(mulErrMacro, isEquivalent, eMulUtContinueOnFail, {
	Error err = mk_cat_error(MacroTestErr::kError1);

	TEST_TRUE(is_equivalent(err, MacroTestErr::kError1));
	TEST_FALSE(is_equivalent(err, MacroTestErr::kError2));
	TEST_FALSE(is_equivalent(err, MacroTestErr::kNone));
})

TEST_FN(mulErrMacro, combinedMacroDef, eMulUtContinueOnFail, {
	TEST_EQ(0, static_cast<int>(CatMacroErr::kOk));
	TEST_EQ(1, static_cast<int>(CatMacroErr::kFail));

	TEST_TRUE(is_error_enum_v<CatMacroErr>);
	TEST_STR_EQ("cat_macro", ErrEnumMssg<CatMacroErr>::category());
	TEST_STR_EQ("Ok", ErrEnumMssg<CatMacroErr>::message(CatMacroErr::kOk));
	TEST_STR_EQ("Failed",
			ErrEnumMssg<CatMacroErr>::message(CatMacroErr::kFail));

	const ErrCategoryId* catId = ErrEnumCategory<CatMacroErr>::get();
	TEST_TRUE(catId != nullptr);
	TEST_EQ(catId, &ErrCategory<::kCatMacroErrCat>::instance());

	Error err = mk_cat_error(CatMacroErr::kFail);
	TEST_EQ(1, err.code());
	TEST_STR_EQ("cat_macro", err.e_cat());
	TEST_STR_EQ("Failed", err.message().c_str());
	TEST_TRUE(err.failed());
})
