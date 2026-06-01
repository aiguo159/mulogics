/*
@file absl_test.cpp

*/

#include <string>

#include "absl/strings/str_cat.h"
#include "absl/strings/str_format.h"

#include "mul/base/unit.h"

TEST_FN(absl, StrFormat, eMulUtContinueOnFail, {
  std::string sa = absl::StrFormat("%d", 101);
  TEST_STR_EQ("101", sa.c_str());
  std::string sb = absl::StrCat("str", sa);
  TEST_STR_EQ("str101", sb.c_str());
})
