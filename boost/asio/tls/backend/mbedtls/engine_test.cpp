#include "gtest/gtest.h"

#include "boost/asio/tls/backend/mbedtls/engine.hpp"

using boost::asio::tls::backend::mbedtls::engine;

TEST(MbedtlsEngine, InitialBufferSizeIsConfigurable) {
  auto orig_size = engine::initial_buffer_size;

  engine::initial_buffer_size = 9000;
  engine eng(nullptr);

  // prepare_input() exposes the full buffer when empty.
  auto input_buf = eng.prepare_input();
  EXPECT_EQ(input_buf.size(), 9000u);

  engine::initial_buffer_size = orig_size;
}

TEST(MbedtlsEngine, PrepareInputDefaultSize) {
  engine eng(nullptr);
  auto buf = eng.prepare_input();
  EXPECT_EQ(buf.size(), engine::initial_buffer_size);
}

TEST(MbedtlsEngine, CommitInputAndGetInputSize) {
  engine eng(nullptr);
  auto buf = eng.prepare_input();
  ASSERT_GE(buf.size(), 10u);

  eng.commit_input(10);
  EXPECT_EQ(eng.get_input_size(), 10u);
}

TEST(MbedtlsEngine, GetOutputInitiallyEmpty) {
  engine eng(nullptr);
  EXPECT_EQ(eng.get_output().size(), 0u);
}

TEST(MbedtlsEngine, ConsumeOutputOnEmpty) {
  engine eng(nullptr);
  // Should not crash or alter state.
  eng.consume_output(100);
  EXPECT_EQ(eng.get_output().size(), 0u);
}

TEST(MbedtlsEngine, NativeHandleNotNull) {
  engine eng(nullptr);
  EXPECT_NE(eng.native_handle(), nullptr);
}
