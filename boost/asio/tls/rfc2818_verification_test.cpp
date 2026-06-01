#include "gtest/gtest.h"
#include <cstring>

#include "boost/asio/tls_mbedtls.hpp"
#include "boost/asio/tls_boringssl.hpp"

// Pull in the header-only implementations.
#include "boost/asio/tls/backend/mbedtls/impl/rfc2818_verification.ipp"
#include "boost/asio/tls/backend/boringssl/impl/rfc2818_verification.ipp"

#include "mbedtls/x509_crt.h"

// ---------------------------------------------------------------------------
// Accessors that expose the protected match_pattern static method.
// ---------------------------------------------------------------------------

namespace {

template <typename RFC>
struct MatchPatternAccessor : public RFC {
  using RFC::RFC;
  static bool test_match(const char* pattern, std::size_t len, const char* host)
  {
    return RFC::match_pattern(pattern, len, host);
  }
};

using MbtAccessor = MatchPatternAccessor<boost::asio::tls_mbedtls::rfc2818_verification>;
using BslAccessor = MatchPatternAccessor<boost::asio::tls_boringssl::rfc2818_verification>;

} // namespace

// ---------------------------------------------------------------------------
// match_pattern tests — same logic in both backends; run against both.
// ---------------------------------------------------------------------------

TEST(rfc2818_verification, MatchPatternExact) {
  EXPECT_TRUE(MbtAccessor::test_match("foo.example.com", 15, "foo.example.com"));
  EXPECT_TRUE(BslAccessor::test_match("foo.example.com", 15, "foo.example.com"));
}

TEST(rfc2818_verification, MatchPatternWildcard) {
  EXPECT_TRUE(MbtAccessor::test_match("*.example.com", 13, "foo.example.com"));
  EXPECT_TRUE(BslAccessor::test_match("*.example.com", 13, "foo.example.com"));
}

TEST(rfc2818_verification, MatchPatternWildcardNoSubdomain) {
  EXPECT_FALSE(MbtAccessor::test_match("*.example.com", 13, "example.com"));
  EXPECT_FALSE(BslAccessor::test_match("*.example.com", 13, "example.com"));
}

TEST(rfc2818_verification, MatchPatternWildcardNested) {
  // Wildcard should not match across label boundaries.
  EXPECT_FALSE(MbtAccessor::test_match("*.example.com", 13, "a.b.example.com"));
  EXPECT_FALSE(BslAccessor::test_match("*.example.com", 13, "a.b.example.com"));
}

TEST(rfc2818_verification, MatchPatternCaseInsensitive) {
  EXPECT_TRUE(MbtAccessor::test_match("Foo.Example.COM", 15, "foo.example.com"));
  EXPECT_TRUE(BslAccessor::test_match("Foo.Example.COM", 15, "foo.example.com"));
}

TEST(rfc2818_verification, MatchPatternMismatch) {
  EXPECT_FALSE(MbtAccessor::test_match("foo.example.com", 15, "bar.example.com"));
  EXPECT_FALSE(BslAccessor::test_match("foo.example.com", 15, "bar.example.com"));
}

TEST(rfc2818_verification, MatchPatternEmpty) {
  EXPECT_FALSE(MbtAccessor::test_match("", 0, "example.com"));
  EXPECT_FALSE(MbtAccessor::test_match("example.com", 11, ""));
  EXPECT_FALSE(BslAccessor::test_match("", 0, "example.com"));
  EXPECT_FALSE(BslAccessor::test_match("example.com", 11, ""));
}

TEST(rfc2818_verification, MatchPatternWildcardAlone) {
  // "*" matches any single label (no dots).
  EXPECT_TRUE(MbtAccessor::test_match("*", 1, "example"));
  EXPECT_FALSE(MbtAccessor::test_match("*", 1, "a.b"));
  EXPECT_TRUE(BslAccessor::test_match("*", 1, "example"));
  EXPECT_FALSE(BslAccessor::test_match("*", 1, "a.b"));
}

// ---------------------------------------------------------------------------
// operator() tests — backend-specific verify_context constructors.
// ---------------------------------------------------------------------------

// ---- mbedTLS ---------------------------------------------------------------

TEST(rfc2818_verification_mbt, PreverifiedFalse) {
  boost::asio::tls_mbedtls::rfc2818_verification v("example.com");
  uint32_t flags = 0;
  boost::asio::tls_mbedtls::verify_context ctx(nullptr, 0, &flags);
  EXPECT_FALSE(v(false, ctx));
}

TEST(rfc2818_verification_mbt, IntermediateCertPassthrough) {
  // depth > 0: operator() should pass through (return preverified).
  mbedtls_x509_crt crt;
  mbedtls_x509_crt_init(&crt);
  uint32_t flags = 0;
  boost::asio::tls_mbedtls::verify_context ctx(&crt, 1, &flags);
  boost::asio::tls_mbedtls::rfc2818_verification v("example.com");
  EXPECT_TRUE(v(true, ctx));
  mbedtls_x509_crt_free(&crt);
}

TEST(rfc2818_verification_mbt, NullCertAtDepthZero) {
  uint32_t flags = 0;
  boost::asio::tls_mbedtls::verify_context ctx(nullptr, 0, &flags);
  boost::asio::tls_mbedtls::rfc2818_verification v("example.com");
  EXPECT_FALSE(v(true, ctx));
}

// ---- BoringSSL -------------------------------------------------------------

TEST(rfc2818_verification_bsl, PreverifiedFalse) {
  boost::asio::tls_boringssl::rfc2818_verification v("example.com");
  boost::asio::tls_boringssl::verify_context ctx(nullptr);
  EXPECT_FALSE(v(false, ctx));
}
