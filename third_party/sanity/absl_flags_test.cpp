/*
@file absl_flags_test.cpp
@brief Sanity test for absl flags library.
*/

#include <string>

#include "absl/flags/flag.h"
#include "absl/flags/parse.h"
#include "absl/flags/reflection.h"

#include "gtest/gtest.h"

ABSL_FLAG(bool, test_bool_flag, false, "A test boolean flag");
ABSL_FLAG(int32_t, test_int_flag, 42, "A test integer flag");
ABSL_FLAG(std::string, test_string_flag, "hello", "A test string flag");
ABSL_FLAG(double, test_double_flag, 3.14, "A test double flag");

TEST(AbslFlagsTest, DefaultValues) {
  EXPECT_FALSE(absl::GetFlag(FLAGS_test_bool_flag));
  EXPECT_EQ(42, absl::GetFlag(FLAGS_test_int_flag));
  EXPECT_EQ("hello", absl::GetFlag(FLAGS_test_string_flag));
  EXPECT_DOUBLE_EQ(3.14, absl::GetFlag(FLAGS_test_double_flag));
}

TEST(AbslFlagsTest, SetValues) {
  absl::SetFlag(&FLAGS_test_bool_flag, true);
  absl::SetFlag(&FLAGS_test_int_flag, 100);
  absl::SetFlag(&FLAGS_test_string_flag, "world");
  absl::SetFlag(&FLAGS_test_double_flag, 2.71);

  EXPECT_TRUE(absl::GetFlag(FLAGS_test_bool_flag));
  EXPECT_EQ(100, absl::GetFlag(FLAGS_test_int_flag));
  EXPECT_EQ("world", absl::GetFlag(FLAGS_test_string_flag));
  EXPECT_DOUBLE_EQ(2.71, absl::GetFlag(FLAGS_test_double_flag));

  // Reset for other tests
  absl::SetFlag(&FLAGS_test_bool_flag, false);
  absl::SetFlag(&FLAGS_test_int_flag, 42);
  absl::SetFlag(&FLAGS_test_string_flag, "hello");
  absl::SetFlag(&FLAGS_test_double_flag, 3.14);
}

TEST(AbslFlagsTest, FindFlag) {
  auto* flag = absl::FindCommandLineFlag("test_int_flag");
  ASSERT_NE(nullptr, flag);
  EXPECT_EQ("test_int_flag", flag->Name());
  EXPECT_EQ("A test integer flag", flag->Help());
}
