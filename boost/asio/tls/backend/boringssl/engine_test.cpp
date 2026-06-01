#include "gtest/gtest.h"

#include "boost/asio/tls/backend/boringssl/engine.hpp"
#include <openssl/ssl.h>

using boost::asio::tls::backend::boringssl::detail::engine;

namespace {

struct SslCtxGuard {
  SSL_CTX* ctx;
  explicit SslCtxGuard() : ctx(::SSL_CTX_new(::TLS_method())) {}
  ~SslCtxGuard() { if (ctx) ::SSL_CTX_free(ctx); }
};

} // namespace

TEST(BoringsslEngine, InitialBufferSizeIsConfigurable) {
  auto orig_size = engine::initial_buffer_size;

  engine::initial_buffer_size = 9000;
  SslCtxGuard g;
  ASSERT_NE(g.ctx, nullptr);
  engine eng(g.ctx);

  auto input_buf = eng.prepare_input();
  EXPECT_EQ(input_buf.size(), 9000u);

  engine::initial_buffer_size = orig_size;
}

TEST(BoringsslEngine, PrepareInputDefaultSize) {
  SslCtxGuard g;
  ASSERT_NE(g.ctx, nullptr);
  engine eng(g.ctx);
  auto buf = eng.prepare_input();
  EXPECT_EQ(buf.size(), engine::initial_buffer_size);
}

TEST(BoringsslEngine, CommitInputAndGetInputSize) {
  SslCtxGuard g;
  ASSERT_NE(g.ctx, nullptr);
  engine eng(g.ctx);
  auto buf = eng.prepare_input();
  ASSERT_GE(buf.size(), 10u);

  eng.commit_input(10);
  EXPECT_EQ(eng.get_input_size(), 10u);
}

TEST(BoringsslEngine, GetOutputInitiallyEmpty) {
  SslCtxGuard g;
  ASSERT_NE(g.ctx, nullptr);
  engine eng(g.ctx);
  EXPECT_EQ(eng.get_output().size(), 0u);
}

TEST(BoringsslEngine, ConsumeOutputOnEmpty) {
  SslCtxGuard g;
  ASSERT_NE(g.ctx, nullptr);
  engine eng(g.ctx);
  eng.consume_output(100);
  EXPECT_EQ(eng.get_output().size(), 0u);
}

TEST(BoringsslEngine, NativeHandleNotNull) {
  SslCtxGuard g;
  ASSERT_NE(g.ctx, nullptr);
  engine eng(g.ctx);
  EXPECT_NE(eng.native_handle(), nullptr);
}
