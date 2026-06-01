/*
@file gmock_test.cpp

Sanity tests for Google Mock (gmock).
Verifies that MOCK_METHOD, EXPECT_CALL, matchers, and actions work correctly.
*/

#include "gmock/gmock.h"
#include "gtest/gtest.h"

using ::testing::_;
using ::testing::An;
using ::testing::Contains;
using ::testing::ElementsAre;
using ::testing::Eq;
using ::testing::Gt;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::StrEq;

// ============================================================================
// Interfaces and mocks under test
// ============================================================================

class Calculator {
public:
	virtual ~Calculator() = default;
	virtual int add(int a, int b) = 0;
	virtual int multiply(int a, int b) = 0;
	virtual double divide(double a, double b) = 0;
	virtual std::string describe(int n) = 0;
};

class MockCalculator : public Calculator {
public:
	MOCK_METHOD(int, add, (int a, int b), (override));
	MOCK_METHOD(int, multiply, (int a, int b), (override));
	MOCK_METHOD(double, divide, (double a, double b), (override));
	MOCK_METHOD(std::string, describe, (int n), (override));
};

class DataStore {
public:
	virtual ~DataStore() = default;
	virtual void put(const std::string &key, int value) = 0;
	virtual int get(const std::string &key) const = 0;
	virtual bool contains(const std::string &key) const = 0;
	virtual const std::vector<std::string> &keys() const = 0;
};

class MockDataStore : public DataStore {
public:
	MOCK_METHOD(void, put, (const std::string &key, int value), (override));
	MOCK_METHOD(int, get, (const std::string &key), (const, override));
	MOCK_METHOD(bool, contains, (const std::string &key), (const, override));
	MOCK_METHOD(const std::vector<std::string> &, keys, (), (const, override));
};

// ============================================================================
// Tests
// ============================================================================

TEST(gmock, BasicReturnValue) {
	MockCalculator calc;
	EXPECT_CALL(calc, add(2, 3)).WillOnce(Return(5));
	EXPECT_EQ(5, calc.add(2, 3));
}

TEST(gmock, WildcardMatcher) {
	MockCalculator calc;
	EXPECT_CALL(calc, multiply(_, _)).WillRepeatedly(Return(42));
	EXPECT_EQ(42, calc.multiply(6, 7));
	EXPECT_EQ(42, calc.multiply(1, 1));
}

TEST(gmock, SpecificMatchers) {
	MockCalculator calc;
	EXPECT_CALL(calc, add(Gt(0), Gt(0))).WillOnce(Return(10));
	EXPECT_EQ(10, calc.add(3, 7));
}

TEST(gmock, MultipleExpectations) {
	MockCalculator calc;
	EXPECT_CALL(calc, add(1, 1)).WillOnce(Return(2));
	EXPECT_CALL(calc, add(2, 2)).WillOnce(Return(4));
	EXPECT_CALL(calc, add(3, 3)).WillOnce(Return(6));
	EXPECT_EQ(2, calc.add(1, 1));
	EXPECT_EQ(4, calc.add(2, 2));
	EXPECT_EQ(6, calc.add(3, 3));
}

TEST(gmock, CallCount) {
	MockCalculator calc;
	EXPECT_CALL(calc, add(_, _)).Times(3).WillRepeatedly(Return(0));
	calc.add(1, 2);
	calc.add(3, 4);
	calc.add(5, 6);
}

TEST(gmock, InSequenceOrdering) {
	MockCalculator calc;
	InSequence seq;
	EXPECT_CALL(calc, add(1, 0)).WillOnce(Return(1));
	EXPECT_CALL(calc, add(2, 0)).WillOnce(Return(2));
	EXPECT_CALL(calc, add(3, 0)).WillOnce(Return(3));
	EXPECT_EQ(1, calc.add(1, 0));
	EXPECT_EQ(2, calc.add(2, 0));
	EXPECT_EQ(3, calc.add(3, 0));
}

TEST(gmock, StringMatcher) {
	MockCalculator calc;
	EXPECT_CALL(calc, describe(Eq(0))).WillOnce(Return("zero"));
	EXPECT_CALL(calc, describe(Gt(0))).WillOnce(Return("positive"));
	EXPECT_EQ("zero", calc.describe(0));
	EXPECT_EQ("positive", calc.describe(1));
}

TEST(gmock, ReturnRef) {
	MockDataStore store;
	std::vector<std::string> expectedKeys = {"alpha", "beta", "gamma"};
	EXPECT_CALL(store, keys()).WillOnce(ReturnRef(expectedKeys));
	const auto &keys = store.keys();
	EXPECT_THAT(keys, ElementsAre("alpha", "beta", "gamma"));
}

TEST(gmock, ContainsMatcher) {
	MockDataStore store;
	std::vector<std::string> storedKeys = {"x", "y", "z"};
	EXPECT_CALL(store, keys()).WillRepeatedly(ReturnRef(storedKeys));
	EXPECT_THAT(store.keys(), Contains("y"));
}

TEST(gmock, NiceMockSuppressesWarnings) {
	// NiceMock suppresses "uninteresting call" warnings.
	NiceMock<MockCalculator> calc;
	EXPECT_CALL(calc, add(1, 1)).WillOnce(Return(2));
	EXPECT_EQ(2, calc.add(1, 1));
	// Unregistered call: no warning, returns default (0).
	calc.multiply(3, 3);
}

TEST(gmock, DefaultReturnValue) {
	NiceMock<MockCalculator> calc;
	// No expectation set: gmock returns default-constructed value (0 for int).
	EXPECT_EQ(0, calc.add(99, 99));
}
