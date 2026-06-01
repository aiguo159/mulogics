/*
@file sloc_trace_unit.cpp

Unit tests for SlocTrace implementations.
*/

#include <iostream>
#include <sstream>

#include "mul/base/sloc_trace.hpp"
#include "mul/base/unit.h"

// Helper to create static source locations at different "call sites"
static std::source_location g_loc1 = std::source_location::current();
static std::source_location g_loc2 = std::source_location::current();
static std::source_location g_loc3 = std::source_location::current();

TEST_FN(slocTrace, listBased, eMulUtContinueOnFail, {
	mul::SlocTrace trace;

	TEST_TRUE(trace.empty());
	TEST_EQ(0u, trace.size());

	trace.add_loc(&g_loc1);
	TEST_FALSE(trace.empty());
	TEST_EQ(1u, trace.size());

	trace.add_loc(&g_loc2);
	trace.add_loc(&g_loc3);
	TEST_EQ(3u, trace.size());

	// Test iteration
	size_t count = 0;
	for ([[maybe_unused]] const auto* loc : trace) {
		++count;
	}
	TEST_EQ(3u, count);
})

TEST_FN(slocTrace, fixed, eMulUtContinueOnFail, {
	mul::SlocTraceFixed<4> trace;

	TEST_TRUE(trace.empty());
	TEST_EQ(0u, trace.size());
	TEST_FALSE(trace.full());
	TEST_EQ(4u, trace.max_size());

	trace.add_loc(&g_loc1);
	TEST_FALSE(trace.empty());
	TEST_EQ(1u, trace.size());

	trace.add_loc(&g_loc2);
	trace.add_loc(&g_loc3);
	TEST_EQ(3u, trace.size());
	TEST_FALSE(trace.full());

	// Add one more to fill it
	static std::source_location loc4 = std::source_location::current();
	trace.add_loc(&loc4);
	TEST_EQ(4u, trace.size());
	TEST_TRUE(trace.full());

	// Adding beyond max should be silently dropped
	static std::source_location loc5 = std::source_location::current();
	trace.add_loc(&loc5);
	TEST_EQ(4u, trace.size());  // Still 4

	// Test iteration
	size_t count = 0;
	for ([[maybe_unused]] const auto* loc : trace) {
		++count;
	}
	TEST_EQ(4u, count);

	// Test copy
	mul::SlocTraceFixed<4> copy = trace;
	TEST_EQ(copy.size(), trace.size());

	// Test print
	std::ostringstream ss;
	trace.trace(ss, " | ");
	std::cout << "  Fixed trace: " << ss.str() << "\n";
})

TEST_FN(slocTrace, hybrid, eMulUtContinueOnFail, {
	mul::SlocTraceHybrid<2> trace;  // Small inline capacity for testing overflow

	TEST_TRUE(trace.empty());
	TEST_EQ(0u, trace.size());
	TEST_TRUE(trace.is_inline());
	TEST_EQ(2u, trace.inline_capacity());

	// Add within inline capacity
	trace.add_loc(&g_loc1);
	trace.add_loc(&g_loc2);
	TEST_EQ(2u, trace.size());
	TEST_TRUE(trace.is_inline());

	// Add one more to trigger overflow
	trace.add_loc(&g_loc3);
	TEST_EQ(3u, trace.size());
	TEST_FALSE(trace.is_inline());  // Now using overflow

	// Add more
	static std::source_location loc4 = std::source_location::current();
	static std::source_location loc5 = std::source_location::current();
	trace.add_loc(&loc4);
	trace.add_loc(&loc5);
	TEST_EQ(5u, trace.size());

	// Test iteration
	size_t count = 0;
	for ([[maybe_unused]] const auto* loc : trace) {
		++count;
	}
	TEST_EQ(5u, count);

	// Test copy (with overflow)
	mul::SlocTraceHybrid<2> copy = trace;
	TEST_EQ(copy.size(), trace.size());
	TEST_FALSE(copy.is_inline());

	// Test move
	mul::SlocTraceHybrid<2> moved = std::move(copy);
	TEST_EQ(5u, moved.size());
	TEST_EQ(0u, copy.size());  // Moved-from is empty

	// Test print
	std::ostringstream ss;
	trace.trace(ss, " | ");
	std::cout << "  Hybrid trace: " << ss.str() << "\n";
})

TEST_FN(slocTrace, hybridNoOverflow, eMulUtContinueOnFail, {
	mul::SlocTraceHybrid<8> trace;  // Large inline, no overflow expected

	trace.add_loc(&g_loc1);
	trace.add_loc(&g_loc2);
	trace.add_loc(&g_loc3);

	TEST_EQ(3u, trace.size());
	TEST_TRUE(trace.is_inline());  // Should stay inline

	// Copy should also be inline
	mul::SlocTraceHybrid<8> copy = trace;
	TEST_TRUE(copy.is_inline());
})
