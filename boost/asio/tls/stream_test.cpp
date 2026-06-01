#include <gtest/gtest.h>
#include <boost/asio.hpp>
#include <openssl/ssl.h>
#include "mbedtls/ssl.h"

#include "boost/asio/tls_mbedtls.hpp"
#include "boost/asio/tls_boringssl.hpp"

using namespace boost::asio;

// ---- Typed fixture over both backends in one binary ----

template<typename Backend>
class StreamTest : public ::testing::Test {};

using BackendTypes = ::testing::Types<
    tls::backend::mbedtls_backend,
    tls::backend::boringssl_backend>;

TYPED_TEST_SUITE(StreamTest, BackendTypes);

TYPED_TEST(StreamTest, MoveSemanticsAndIsOpen) {
  using stream_t = tls::stream<ip::tcp::socket, TypeParam>;
  io_context ioc;

  stream_t original(ioc);
  EXPECT_FALSE(original.is_open());

  stream_t moved(std::move(original));
  EXPECT_FALSE(moved.is_open());

  stream_t assigned(ioc);
  assigned = std::move(moved);
  EXPECT_FALSE(assigned.is_open());
}

TYPED_TEST(StreamTest, SessionResumption) {
  using stream_t = tls::stream<ip::tcp::socket, TypeParam>;
  io_context ioc;
  stream_t s(ioc);

  if constexpr (TypeParam::backend == tls::backend_id::mbedtls) {
    mbedtls_ssl_session session;
    mbedtls_ssl_session_init(&session);
    // Returns false: zero-initialised session lacks valid ciphersuites.
    EXPECT_FALSE(s.set_session(&session));
    mbedtls_ssl_session_free(&session);
  } else {
    SSL_CTX* ctx = SSL_CTX_new(TLS_method());
    SSL_SESSION* session = SSL_SESSION_new(ctx);
    // Returns false: empty session with no negotiated params.
    EXPECT_FALSE(s.set_session(session));
    SSL_SESSION_free(session);
    SSL_CTX_free(ctx);
  }
}
