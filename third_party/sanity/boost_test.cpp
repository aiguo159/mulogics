/*
@file boost_test.cpp
@brief Sanity test for boost libraries (asio, system, beast).
*/

#include <string>

#include "boost/asio.hpp"
#include "boost/system/error_code.hpp"
#include "boost/beast/core.hpp"
#include "boost/beast/http.hpp"

#include "gtest/gtest.h"

namespace asio = boost::asio;
namespace beast = boost::beast;
namespace http = beast::http;

TEST(BoostAsioTest, IoContext) {
  asio::io_context io;
  EXPECT_FALSE(io.stopped());
}

TEST(BoostAsioTest, Resolver) {
  asio::io_context io;
  asio::ip::tcp::resolver resolver(io);
  // Just verify it compiles and can be created
  EXPECT_TRUE(true);
}

TEST(BoostSystemTest, ErrorCode) {
  boost::system::error_code ec;
  EXPECT_FALSE(ec);  // No error
  EXPECT_EQ(0, ec.value());
}

TEST(BoostBeastTest, HttpRequest) {
  http::request<http::string_body> req{http::verb::get, "/", 11};
  req.set(http::field::host, "example.com");
  req.set(http::field::user_agent, "test");

  EXPECT_EQ(http::verb::get, req.method());
  EXPECT_EQ("/", req.target());
  EXPECT_EQ("example.com", req[http::field::host]);
}

TEST(BoostBeastTest, HttpResponse) {
  http::response<http::string_body> res{http::status::ok, 11};
  res.set(http::field::content_type, "text/plain");
  res.body() = "Hello, World!";
  res.prepare_payload();

  EXPECT_EQ(http::status::ok, res.result());
  EXPECT_EQ("Hello, World!", res.body());
}
