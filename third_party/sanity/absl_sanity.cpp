/*
@file absl_test.cpp

*/

#include <iostream>
#include <string>

#include "absl/strings/str_cat.h"
#include "absl/strings/str_format.h"

int main()
{
  std::string sa = absl::StrFormat("%d", 101);
  std::string sb = absl::StrCat("str", sa);
  std::cout << sa << ", " << sb << "\n";

  return 0;
}
