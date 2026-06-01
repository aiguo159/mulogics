/*
@file mbedtls_test.cpp
@brief Sanity test for mbedtls library.
*/

#include <cstring>
#include <string>

#include "mbedtls/md.h"
#include "mbedtls/sha256.h"
#include "mbedtls/base64.h"
#include "mbedtls/version.h"

#include "gtest/gtest.h"

TEST(MbedtlsTest, Version) {
  char version[32];
  mbedtls_version_get_string(version);
  EXPECT_GT(strlen(version), 0u);
}

TEST(MbedtlsTest, Sha256) {
  const unsigned char input[] = "hello";
  unsigned char output[32];

  int ret = mbedtls_sha256(input, 5, output, 0);
  EXPECT_EQ(0, ret);

  // SHA256 of "hello" starts with 0x2c, 0xf2...
  EXPECT_EQ(0x2c, output[0]);
  EXPECT_EQ(0xf2, output[1]);
}

TEST(MbedtlsTest, Base64Encode) {
  const unsigned char input[] = "Hello";
  unsigned char output[32];
  size_t olen = 0;

  int ret = mbedtls_base64_encode(output, sizeof(output), &olen, input, 5);
  EXPECT_EQ(0, ret);
  EXPECT_STREQ("SGVsbG8=", reinterpret_cast<char*>(output));
}

TEST(MbedtlsTest, Base64Decode) {
  const unsigned char input[] = "SGVsbG8=";
  unsigned char output[32];
  size_t olen = 0;

  int ret = mbedtls_base64_decode(output, sizeof(output), &olen, input, 8);
  EXPECT_EQ(0, ret);
  EXPECT_EQ(5u, olen);
  EXPECT_EQ(0, memcmp("Hello", output, 5));
}
