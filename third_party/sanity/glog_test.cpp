/*
@file glog_test.cpp
@brief Sanity test for glog library.
*/

#include <string>
#include <sstream>

#include "glog/logging.h"
#include "gtest/gtest.h"

class GlogTest : public ::testing::Test {
 protected:
  void SetUp() override {
    // Initialize glog for testing
    // Note: In real applications, this is typically done in main()
    static bool initialized = false;
    if (!initialized) {
      google::InitGoogleLogging("glog_test");
      FLAGS_logtostderr = true;  // Log to stderr for testing
      initialized = true;
    }
  }
};

TEST_F(GlogTest, InfoLog) {
  // Just verify it compiles and doesn't crash
  LOG(INFO) << "Test info message";
  EXPECT_TRUE(true);
}

TEST_F(GlogTest, WarningLog) {
  LOG(WARNING) << "Test warning message";
  EXPECT_TRUE(true);
}

TEST_F(GlogTest, ConditionalLog) {
  int x = 5;
  LOG_IF(INFO, x > 0) << "x is positive: " << x;
  EXPECT_TRUE(true);
}

TEST_F(GlogTest, Check) {
  int value = 42;
  CHECK_EQ(value, 42) << "Value should be 42";
  CHECK_GT(value, 0) << "Value should be positive";
  CHECK_NE(value, 0) << "Value should not be zero";
  EXPECT_TRUE(true);
}

TEST_F(GlogTest, VerboseLog) {
  VLOG(1) << "Verbose level 1 message";
  VLOG(2) << "Verbose level 2 message";
  EXPECT_TRUE(true);
}
