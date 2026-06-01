/*
@file gflags_test.cpp
@brief Sanity test for gflags library.
*/

#include <string>

#include "gflags/gflags.h"
#include "gtest/gtest.h"

DEFINE_bool(test_flag, false, "A test flag");
DEFINE_int32(test_int, 42, "A test integer");
DEFINE_string(test_string, "hello", "A test string");

TEST(GflagsTest, DefaultValues) {
  EXPECT_FALSE(FLAGS_test_flag);
  EXPECT_EQ(42, FLAGS_test_int);
  EXPECT_EQ("hello", FLAGS_test_string);
}

TEST(GflagsTest, SetValues) {
  FLAGS_test_flag = true;
  FLAGS_test_int = 100;
  FLAGS_test_string = "world";

  EXPECT_TRUE(FLAGS_test_flag);
  EXPECT_EQ(100, FLAGS_test_int);
  EXPECT_EQ("world", FLAGS_test_string);
}
