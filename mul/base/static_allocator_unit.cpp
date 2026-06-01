/**
@file static_allocator_unit.cpp

@brief Unit tests for static_allocator.hpp.
*/

#include "mul/base/static_allocator.hpp"
#include "mul/base/unit.h"

#include <cstring>
#include <list>
#include <stdexcept>
#include <string>
#include <vector>

using namespace mul;

// ============================================================================
// Test Allocator_c Concept
// ============================================================================

TEST_FN(StaticAllocator, allocator_concept, eMulUtContinueOnFail, {
	// std::allocator satisfies concept
	static_assert(Allocator_c<std::allocator<int>>);
	static_assert(Allocator_c<std::allocator<double>>);
	static_assert(Allocator_c<std::allocator<std::string>>);

	// StaticPmrAllocator satisfies concept
	static_assert(Allocator_c<StaticPmrAllocator<int>>);
	static_assert(Allocator_c<StaticPmrAllocator<double>>);

	// std::pmr::polymorphic_allocator also satisfies
	static_assert(Allocator_c<std::pmr::polymorphic_allocator<int>>);

	TEST_TRUE(true);  // If we get here, static_asserts passed
})

// ============================================================================
// Test StaticPmrAllocator
// ============================================================================

// Define distinct allocator templates using tags
template<typename T> using TestPmrAlloc1 = StaticPmrAllocator<T, struct TestTag1>;
template<typename T> using TestPmrAlloc2 = StaticPmrAllocator<T, struct TestTag2>;

TEST_FN(StaticAllocator, null_memory_resource, eMulUtContinueOnFail, {
	// NullMemoryResource throws std::bad_alloc on allocate
	bool caught = false;
	try {
		(void)NullMemoryResource::instance()->allocate(1, 1);
	} catch (const std::bad_alloc&) {
		caught = true;
	}
	TEST_TRUE(caught);
})

TEST_FN(StaticAllocator, pmr_default_resource, eMulUtContinueOnFail, {
	// Default is NullMemoryResource (fail-fast if not configured)
	using UnconfiguredAlloc = StaticPmrAllocator<int, struct UnconfiguredTag>;
	TEST_EQ(NullMemoryResource::instance(), UnconfiguredAlloc::get_resource());

	// Allocation without set_resource() throws
	UnconfiguredAlloc alloc;
	bool caught = false;
	try {
		(void)alloc.allocate(1);
	} catch (const std::bad_alloc&) {
		caught = true;
	}
	TEST_TRUE(caught);

	// After setting resource, allocation works
	TestPmrAlloc1<int>::set_resource(std::pmr::new_delete_resource());
	TestPmrAlloc1<int> alloc2;
	int* p = alloc2.allocate(1);
	TEST_NE(nullptr, p);
	*p = 999;
	TEST_EQ(999, *p);
	alloc2.deallocate(p, 1);
})

TEST_FN(StaticAllocator, pmr_custom_resource, eMulUtContinueOnFail, {
	// Create a buffer for monotonic resource
	char buffer[1024];
	std::pmr::monotonic_buffer_resource mono{buffer, sizeof(buffer)};

	// Set custom resource (any type can be used to configure)
	TestPmrAlloc2<int>::set_resource(&mono);
	TEST_EQ(&mono, TestPmrAlloc2<int>::get_resource());

	// Allocate from the buffer
	TestPmrAlloc2<int> alloc;
	int* p1 = alloc.allocate(1);
	int* p2 = alloc.allocate(1);
	TEST_NE(nullptr, p1);
	TEST_NE(nullptr, p2);

	*p1 = 111;
	*p2 = 222;
	TEST_EQ(111, *p1);
	TEST_EQ(222, *p2);

	// Deallocate (monotonic doesn't actually free, but no crash)
	alloc.deallocate(p2, 1);
	alloc.deallocate(p1, 1);

	// Reset to default for other tests
	TestPmrAlloc2<int>::set_resource(std::pmr::new_delete_resource());
})

TEST_FN(StaticAllocator, pmr_multi_alloc, eMulUtContinueOnFail, {
	// Must set resource before allocation
	TestPmrAlloc1<double>::set_resource(std::pmr::new_delete_resource());

	// Test multi-object allocation
	TestPmrAlloc1<double> alloc;
	double* arr = alloc.allocate(5);
	TEST_NE(nullptr, arr);

	for (int i = 0; i < 5; ++i) {
		arr[i] = i * 1.5;
	}
	TEST_EQ(0.0, arr[0]);
	TEST_EQ(6.0, arr[4]);

	alloc.deallocate(arr, 5);
})

TEST_FN(StaticAllocator, pmr_over_aligned, eMulUtContinueOnFail, {
	// Test over-aligned types
	struct alignas(64) CacheLineAligned {
		int data[16];
	};
	static_assert(alignof(CacheLineAligned) == 64);

	StaticPmrAllocator<CacheLineAligned>::set_resource(
		std::pmr::new_delete_resource());
	StaticPmrAllocator<CacheLineAligned> alloc;

	auto* p = alloc.allocate(1);
	TEST_NE(nullptr, p);
	TEST_EQ(0u, reinterpret_cast<uintptr_t>(p) % 64);  // Verify alignment

	p->data[0] = 42;
	TEST_EQ(42, p->data[0]);

	alloc.deallocate(p, 1);

	// Array of over-aligned
	auto* arr = alloc.allocate(4);
	TEST_NE(nullptr, arr);
	TEST_EQ(0u, reinterpret_cast<uintptr_t>(arr) % 64);
	alloc.deallocate(arr, 4);
})

// ============================================================================
// Test NullStdAllocator
// ============================================================================

TEST_FN(StaticAllocator, null_std_allocator, eMulUtContinueOnFail, {
	// NullStdAllocator satisfies concept
	static_assert(Allocator_c<NullStdAllocator<int>>);
	static_assert(Allocator_c<NullStdAllocator<double>>);

	// Allocate throws std::bad_alloc
	NullStdAllocator<int> alloc;
	bool caught = false;
	try {
		(void)alloc.allocate(1);
	} catch (const std::bad_alloc&) {
		caught = true;
	}
	TEST_TRUE(caught);

	// Deallocate is no-op (no crash)
	alloc.deallocate(nullptr, 1);

	// Equality
	NullStdAllocator<int> a1;
	NullStdAllocator<int> a2;
	NullStdAllocator<double> a3;
	TEST_TRUE(a1 == a2);
	TEST_TRUE(a1 == a3);
})

// ============================================================================
// Test StaticStdAllocator
// ============================================================================

TEST_FN(StaticAllocator, static_std_allocator_unconfigured, eMulUtContinueOnFail, {
	// StaticStdAllocator throws std::bad_alloc if not configured
	using UnconfiguredAlloc = StaticStdAllocator<long, std::allocator, struct UnconfiguredTag>;

	// Not configured initially
	TEST_FALSE(UnconfiguredAlloc::is_configured());

	UnconfiguredAlloc alloc;
	bool caught = false;
	try {
		(void)alloc.allocate(1);
	} catch (const std::bad_alloc&) {
		caught = true;
	}
	TEST_TRUE(caught);

	// Still not configured (no set_allocator called)
	TEST_FALSE(UnconfiguredAlloc::is_configured());
})

TEST_FN(StaticAllocator, static_std_allocator_basic, eMulUtContinueOnFail, {
	// StaticStdAllocator satisfies concept
	static_assert(Allocator_c<StaticStdAllocator<int, std::allocator>>);

	// Set up with std::allocator
	std::allocator<int> stdAlloc;
	using IntAlloc = StaticStdAllocator<int, std::allocator, struct BasicTag>;
	IntAlloc::set_allocator(stdAlloc);
	TEST_NE(nullptr, IntAlloc::get_allocator());
	TEST_TRUE(IntAlloc::is_configured());

	// Allocate and deallocate
	IntAlloc alloc;
	int* p = alloc.allocate(1);
	TEST_NE(nullptr, p);
	*p = 42;
	TEST_EQ(42, *p);
	alloc.deallocate(p, 1);
})

TEST_FN(StaticAllocator, static_std_allocator_array, eMulUtContinueOnFail, {
	std::allocator<double> stdAlloc;
	using DblAlloc = StaticStdAllocator<double, std::allocator, struct ArrayTag>;
	DblAlloc::set_allocator(stdAlloc);

	DblAlloc alloc;
	double* arr = alloc.allocate(5);
	TEST_NE(nullptr, arr);

	for (int i = 0; i < 5; ++i) {
		arr[i] = i * 2.5;
	}
	TEST_EQ(0.0, arr[0]);
	TEST_EQ(10.0, arr[4]);

	alloc.deallocate(arr, 5);
})

TEST_FN(StaticAllocator, static_std_allocator_equality, eMulUtContinueOnFail, {
	using IntAlloc = StaticStdAllocator<int, std::allocator, struct EqTag>;

	IntAlloc a1;
	IntAlloc a2;

	// Same static instance means equal
	TEST_TRUE(a1 == a2);

	// Cross-type comparison (same Allocator_tt and Tag)
	using LongAlloc = StaticStdAllocator<long, std::allocator, struct EqTag>;
	LongAlloc a3;
	TEST_TRUE(a1 == a3);
})

// Tag for list test - defined at namespace scope
struct ListTestTag;

TEST_FN(StaticAllocator, static_std_allocator_with_list, eMulUtContinueOnFail, {
	// Node-based container test - rebind should auto-configure
	std::allocator<int> stdAlloc;

	using IntListAlloc = StaticStdAllocator<int, std::allocator, ListTestTag>;

	// Configure the int allocator
	IntListAlloc::set_allocator(stdAlloc);
	TEST_TRUE(IntListAlloc::is_configured());

	// Create a list - it will rebind to node type internally
	std::list<int, IntListAlloc> myList;

	// Push elements - this uses the rebound allocator
	myList.push_back(10);
	myList.push_back(20);
	myList.push_back(30);

	TEST_EQ(3u, myList.size());
	TEST_EQ(10, myList.front());
	TEST_EQ(30, myList.back());

	// Clear and verify
	myList.clear();
	TEST_EQ(0u, myList.size());
})

// ============================================================================
// Test std::allocator compatibility
// ============================================================================

TEST_FN(StaticAllocator, std_allocator_traits, eMulUtContinueOnFail, {
	using Alloc = StaticPmrAllocator<int>;
	using Traits = std::allocator_traits<Alloc>;

	// Verify allocator_traits provides expected types
	static_assert(std::is_same_v<Traits::value_type, int>);
	static_assert(std::is_same_v<Traits::pointer, int*>);
	static_assert(std::is_same_v<Traits::const_pointer, const int*>);
	static_assert(std::is_same_v<Traits::size_type, size_t>);
	static_assert(std::is_same_v<Traits::difference_type, ptrdiff_t>);

	TEST_TRUE(true);
})

TEST_FN(StaticAllocator, rebind, eMulUtContinueOnFail, {
	using Alloc = StaticPmrAllocator<int>;
	using Traits = std::allocator_traits<Alloc>;

	// Rebind to different type
	using ReboundAlloc = Traits::rebind_alloc<double>;
	static_assert(Allocator_c<ReboundAlloc>);
	static_assert(std::is_same_v<ReboundAlloc::value_type, double>);

	TEST_TRUE(true);
})

TEST_FN(StaticAllocator, use_with_vector, eMulUtContinueOnFail, {
	// Set resource before container use
	using VecAlloc = StaticPmrAllocator<int, struct VecTag>;
	VecAlloc::set_resource(std::pmr::new_delete_resource());

	// Use allocator with std::vector
	std::vector<int, VecAlloc> vec;
	vec.push_back(1);
	vec.push_back(2);
	vec.push_back(3);

	TEST_EQ(3u, vec.size());
	TEST_EQ(1, vec[0]);
	TEST_EQ(2, vec[1]);
	TEST_EQ(3, vec[2]);

	vec.clear();
	vec.shrink_to_fit();
})

TEST_FN(StaticAllocator, allocator_equality, eMulUtContinueOnFail, {
	// Explicitly configure both to same resource for self-contained test
	auto* testResource = std::pmr::new_delete_resource();
	StaticPmrAllocator<int>::set_resource(testResource);
	StaticPmrAllocator<double>::set_resource(testResource);

	StaticPmrAllocator<int> a1;
	StaticPmrAllocator<int> a2;
	StaticPmrAllocator<double> a3;

	// Same tag and same resource means equal
	TEST_TRUE(a1 == a2);
	TEST_TRUE(a1 == a3);  // Cross-type comparison (same Tag, same resource)

	// Different Tags produce incomparable types
	using OtherTagAlloc = StaticPmrAllocator<int, struct OtherTag>;
	OtherTagAlloc b1;
	(void)b1;  // a1 == b1 would not compile (different Tag types)

	TEST_TRUE(true);
})

// ============================================================================
// Test Helper Functions
// ============================================================================

TEST_FN(StaticAllocator, allocator_new_delete, eMulUtContinueOnFail, {
	struct TestObj {
		int value;
		std::string name;
		TestObj(int v, const char* n) : value(v), name(n) {}
	};

	// Set resource
	StaticPmrAllocator<TestObj>::set_resource(std::pmr::new_delete_resource());
	StaticPmrAllocator<TestObj> alloc;

	// Use allocator_new helper
	TestObj* obj = allocator_new(alloc, 123, "test");
	TEST_NE(nullptr, obj);
	TEST_EQ(123, obj->value);
	TEST_STR_EQ("test", obj->name.c_str());

	// Use allocator_delete helper
	allocator_delete(alloc, obj);
})

TEST_FN(StaticAllocator, allocator_delete_nullptr, eMulUtContinueOnFail, {
	StaticPmrAllocator<int>::set_resource(std::pmr::new_delete_resource());
	StaticPmrAllocator<int> alloc;

	// allocator_delete on nullptr is a no-op
	allocator_delete(alloc, static_cast<int*>(nullptr));

	TEST_TRUE(true);
})

// ============================================================================
// Test Type-Erased Usage Pattern (like ErrDetails)
// ============================================================================

// Base class with virtual del_self
struct Base {
	virtual void del_self() noexcept = 0;
	virtual Base* clone() = 0;
	virtual int value() const = 0;
	virtual ~Base() = default;
};

// Forward declare tags and allocators
struct DerivedTag1;
struct DerivedTag2;
template<typename T> using PmrAlloc1 = StaticPmrAllocator<T, DerivedTag1>;
template<typename T> using PmrAlloc2 = StaticPmrAllocator<T, DerivedTag2>;

struct DerivedA;
struct DerivedB;
using DerivedAAlloc = PmrAlloc1<DerivedA>;
using DerivedBAlloc = PmrAlloc2<DerivedB>;

struct DerivedA : Base {
	int val_;
	explicit DerivedA(int v) : val_(v) {}

	void del_self() noexcept override {
		DerivedAAlloc alloc;
		std::destroy_at(this);
		alloc.deallocate(this, 1);
	}

	Base* clone() override {
		DerivedAAlloc alloc;
		return allocator_new(alloc, val_);
	}

	int value() const override { return val_; }

	static DerivedA* create(int v) {
		DerivedAAlloc alloc;
		return allocator_new(alloc, v);
	}
};

struct DerivedB : Base {
	int val_;
	explicit DerivedB(int v) : val_(v) {}

	void del_self() noexcept override {
		DerivedBAlloc alloc;
		std::destroy_at(this);
		alloc.deallocate(this, 1);
	}

	Base* clone() override {
		DerivedBAlloc alloc;
		return allocator_new(alloc, val_);
	}

	int value() const override { return val_; }

	static DerivedB* create(int v) {
		DerivedBAlloc alloc;
		return allocator_new(alloc, v);
	}
};

TEST_FN(StaticAllocator, type_erased_usage, eMulUtContinueOnFail, {
	// Set resources
	DerivedAAlloc::set_resource(std::pmr::new_delete_resource());
	DerivedBAlloc::set_resource(std::pmr::new_delete_resource());

	// Create with different allocators
	Base* a = DerivedA::create(100);
	TEST_NE(nullptr, a);
	TEST_EQ(100, a->value());

	// Clone (uses same allocator via vtable)
	Base* a2 = a->clone();
	TEST_NE(nullptr, a2);
	TEST_EQ(100, a2->value());
	TEST_NE(a, a2);

	// Delete via type-erased pointer
	a->del_self();
	a2->del_self();
})

TEST_FN(StaticAllocator, mixed_allocators, eMulUtContinueOnFail, {
	// Ensure resources are set
	DerivedAAlloc::set_resource(std::pmr::new_delete_resource());
	DerivedBAlloc::set_resource(std::pmr::new_delete_resource());

	// Different allocator types can coexist
	Base* objA = DerivedA::create(1);
	Base* objB = DerivedB::create(2);

	TEST_EQ(1, objA->value());
	TEST_EQ(2, objB->value());

	// Each uses correct deallocator via vtable
	objA->del_self();
	objB->del_self();
})

// ============================================================================
// Test Exception Safety
// ============================================================================

struct ThrowOnConstruct {
	ThrowOnConstruct(bool shouldThrow) {
		if (shouldThrow) {
			throw std::runtime_error("construction failed");
		}
	}
};

TEST_FN(StaticAllocator, exception_safety, eMulUtContinueOnFail, {
	StaticPmrAllocator<ThrowOnConstruct>::set_resource(
		std::pmr::new_delete_resource());
	StaticPmrAllocator<ThrowOnConstruct> alloc;

	// Normal construction succeeds
	auto* good = allocator_new(alloc, false);
	TEST_NE(nullptr, good);
	allocator_delete(alloc, good);

	// Throwing construction doesn't leak
	bool caught = false;
	try {
		(void)allocator_new(alloc, true);
	} catch (const std::runtime_error& e) {
		(void)e;
		caught = true;
	}
	TEST_TRUE(caught);
})
