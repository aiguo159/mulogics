/*
@file absl_test.cpp

*/

#include <string>

#include "absl/strings/str_cat.h"
#include "absl/strings/str_format.h"

#include "gtest/gtest.h"

TEST(AbslTest, StrFormat) {
  std::string sa = absl::StrFormat("%d", 101);
  EXPECT_EQ("101", sa);
  std::string sb = absl::StrCat("str", sa);
  EXPECT_EQ("str101", sb);
}
