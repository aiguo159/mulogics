#include "gtest/gtest.h"

#include "boost/asio/tls/backend/mbedtls/types.hpp"
#include "boost/asio/tls/backend/mbedtls/verify_context.hpp"

using boost::asio::tls::backend::mbedtls::verify_context;

TEST(MbedtlsTypes, Basics) {
}

TEST(MbedtlsTypes, EndpointType) {
  using boost::asio::tls::endpoint_type;
  EXPECT_EQ(endpoint_type::tls_client, MBEDTLS_SSL_IS_CLIENT);
  EXPECT_EQ(endpoint_type::tls_server, MBEDTLS_SSL_IS_SERVER);
  EXPECT_NE(endpoint_type::unknown, endpoint_type::tls_client);
  EXPECT_NE(endpoint_type::unknown, endpoint_type::tls_server);
}

TEST(MbedtlsTypes, TlsEndpointTypeNull) {
  using boost::asio::tls::detail::tls_endpoint_type;
  EXPECT_EQ(boost::asio::tls::endpoint_type::unknown, tls_endpoint_type(nullptr));
}

TEST(CertVerifyContext, ConstructAndAccess) {
  mbedtls_x509_crt crt;
  mbedtls_x509_crt_init(&crt);
  uint32_t flags = 0;

  verify_context ctx(&crt, 0, &flags);
  EXPECT_EQ(&crt, ctx.native_handle());
  EXPECT_EQ(0, ctx.depth());
  EXPECT_EQ(0u, ctx.flags());

  ctx.set_flags(MBEDTLS_X509_BADCERT_OTHER);
  EXPECT_EQ(MBEDTLS_X509_BADCERT_OTHER, ctx.flags());
  EXPECT_EQ(MBEDTLS_X509_BADCERT_OTHER, flags);

  mbedtls_x509_crt_free(&crt);
}

TEST(CertVerifyContext, Depth) {
  uint32_t flags = 0;
  verify_context ctx(nullptr, 3, &flags);
  EXPECT_EQ(nullptr, ctx.native_handle());
  EXPECT_EQ(3, ctx.depth());
}
