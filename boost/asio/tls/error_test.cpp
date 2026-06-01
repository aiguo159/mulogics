#include "gtest/gtest.h"
#include <iostream>

#define BOOST_ASIO_HEADER_ONLY 1
#include "boost/asio/tls/error.hpp"
#include "boost/asio/tls/backend/mbedtls/error.hpp"
#include "boost/asio/tls/backend/boringssl/error.hpp"

// ---- Common stream error tests ----

TEST(error, StreamCategoryName) {
  const auto& cat = boost::asio::tls::error::get_stream_category();
  EXPECT_STREQ("asio.tls.stream", cat.name());
}

TEST(error, StreamTruncatedMessage) {
  const auto& cat = boost::asio::tls::error::get_stream_category();
  EXPECT_EQ("stream truncated",
      cat.message(boost::asio::tls::error::stream_truncated));
}

// ---- mbedTLS error tests ----

TEST(error, MbtTlsCategoryName) {
  const auto& cat = boost::asio::error::get_tls_category();
  EXPECT_STREQ("asio.tls", cat.name());
}

TEST(error, MbtNullTlsCtxtMessage) {
  const auto& cat = boost::asio::error::get_tls_category();
  std::string msg = cat.message(boost::asio::tls::backend::mbedtls::error_code::null_tls_ctxt);
  EXPECT_NE(std::string::npos, msg.find("null tls context"));
}

TEST(error, MbtErrorMessage) {
  // MBEDTLS_ERR_SSL_BAD_INPUT_DATA = -0x7100
  const auto& cat = boost::asio::error::get_tls_category();
  std::string msg = cat.message(-0x7100);
  EXPECT_EQ(std::string::npos, msg.find("native mbedtls error"));
  EXPECT_NE(std::string::npos, msg.find("asio.tls:"));
}

TEST(error, MbtMapNativeErrorConnReset) {
  boost::system::error_code ec;
  boost::asio::tls::backend::mbedtls::error::map_native_error(ec, MBEDTLS_ERR_NET_CONN_RESET);
  EXPECT_EQ(ec, make_error_code(boost::system::errc::broken_pipe));
}

TEST(error, MbtMapNativeErrorInvalidContext) {
  boost::system::error_code ec;
  boost::asio::tls::backend::mbedtls::error::map_native_error(ec, MBEDTLS_ERR_NET_INVALID_CONTEXT);
  EXPECT_EQ(ec, make_error_code(boost::system::errc::bad_file_descriptor));
}

TEST(error, MbtMapNativeErrorOther) {
  boost::system::error_code ec;
  boost::asio::tls::backend::mbedtls::error::map_native_error(ec, -0x7100);
  EXPECT_EQ(ec.category().name(), std::string("asio.tls"));
}

// ---- BoringSSL error tests ----

TEST(error, BslCategoryName) {
  const auto& cat = boost::asio::error::get_bsl_category();
  EXPECT_STREQ("asio.bsl", cat.name());
}
