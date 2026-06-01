//
// tls/detail/engine.hpp
// ~~~~~~~~~~~~~~~~~~~~~
//
// Adapted from ssl/detail/engine.hpp for mbedTLS.
//
// Copyright (c) 2003-2018 Christopher M. Kohlhoff (chris at kohlhoff dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef BOOST_ASIO_TLS_BACKEND_MBEDTLS_ENGINE_HPP
#define BOOST_ASIO_TLS_BACKEND_MBEDTLS_ENGINE_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/asio/error.hpp>

#include "boost/asio/tls/backend/mbedtls/error.hpp"
#include "boost/asio/tls/backend/mbedtls/types.hpp"
#include "boost/asio/tls/backend/mbedtls/verify_context.hpp"
#include "boost/asio/tls/handshake_type.hpp"
#include "boost/asio/tls/error.hpp"
#include "mbedtls/error.h"

#include <algorithm>
#include <cstring>
#include <vector>
#include <functional>

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace mbedtls {

class engine
{
public:
  enum want
  {
    want_input_and_retry = -2,
    want_output_and_retry = -1,
    want_nothing = 0,
    want_output = 1
  };

  enum {
    max_tls_record_size = 17 * 1024
  };
  
  // Configurable initial buffer size (1.5K typical MTU).
  // Intentionally mutable to allow application-level tuning before any TLS
  // operations are started. Must not be modified concurrently with active
  // TLS connections; treat as a startup configuration knob.
  inline static std::size_t initial_buffer_size = 1536;

  void* app_data_ = nullptr;
  std::function<bool(bool, verify_context&)> verify_callback_;
  mbedtls_ssl_config local_conf_;
  bool has_local_conf_ = false;

  struct ssl_deleter
  {
    void operator()(mbedtls_ssl_context* ssl) const
    {
      if (ssl) {
        mbedtls_ssl_free(ssl);
        delete ssl;
      }
    }
  };

  // Construct with a config. Heap allocates context internally safely.
  explicit engine(mbedtls_ssl_config* conf)
    : ssl_(new mbedtls_ssl_context),
      output_buf_(initial_buffer_size),
      output_size_(0),
      input_buf_(initial_buffer_size),
      input_start_(0),
      input_size_(0)
  {
    mbedtls_ssl_init(ssl_.get());
    if (conf) {
      mbedtls_ssl_setup(ssl_.get(), conf);
    }
    mbedtls_ssl_set_bio(ssl_.get(), this, &engine::bio_send, &engine::bio_recv, nullptr);
  }

#if defined(BOOST_ASIO_HAS_MOVE) || defined(__GXX_EXPERIMENTAL_CXX0X__)
  engine(engine&& other) noexcept
    : ssl_(std::move(other.ssl_)),
      output_buf_(std::move(other.output_buf_)),
      output_size_(other.output_size_),
      input_buf_(std::move(other.input_buf_)),
      input_start_(other.input_start_),
      input_size_(other.input_size_)
  {
    if (ssl_) {
      mbedtls_ssl_set_bio(ssl_.get(), this, &engine::bio_send, &engine::bio_recv, nullptr);
    }
    other.output_size_ = 0;
    other.input_size_ = 0;
    other.input_start_ = 0;
  }

  engine& operator=(engine&& other) noexcept
  {
    if (this != &other) {
      ssl_ = std::move(other.ssl_);
      output_buf_ = std::move(other.output_buf_);
      output_size_ = other.output_size_;
      input_buf_ = std::move(other.input_buf_);
      input_start_ = other.input_start_;
      input_size_ = other.input_size_;
      if (ssl_) {
        mbedtls_ssl_set_bio(ssl_.get(), this, &engine::bio_send, &engine::bio_recv, nullptr);
      }
      other.output_size_ = 0;
      other.input_size_ = 0;
      other.input_start_ = 0;
    }
    return *this;
  }
#endif

  ~engine() = default;

  void set_ssl_context(mbedtls_ssl_config* conf)
  {
    if (ssl_ && conf) {
      mbedtls_ssl_setup(ssl_.get(), conf);
      mbedtls_ssl_set_bio(ssl_.get(), this, &engine::bio_send, &engine::bio_recv, nullptr);
    }
  }
  
  mbedtls_ssl_context* native_handle() { return ssl_.get(); }
  
  void set_app_data(void* data) { app_data_ = data; }

  void set_tlsext_host_name(const std::string& name, boost::system::error_code& ec)
  {
    int ret = mbedtls_ssl_set_hostname(ssl_.get(), name.c_str());
    if (ret != 0)
      ec = boost::asio::error::make_error_code((boost::asio::error::tls_errors)ret);
    else
      ec = boost::system::error_code();
  }

  // Set a per-connection verify callback.
  // Precondition: base_conf (and the conf_ctxt that owns it) must outlive
  // this engine. local_conf_ is a shallow copy of *base_conf and retains
  // raw pointers into the original configuration (cert chain, RNG, etc.).
  template <typename VerifyCallback, typename ContextNativeHandle>
  void set_verify_callback(VerifyCallback callback, ContextNativeHandle base_conf)
  {
    verify_callback_ = callback;
    if (!has_local_conf_ && base_conf) {
      has_local_conf_ = true;
      local_conf_ = *base_conf; // shallow clone
      const_cast<const mbedtls_ssl_config*&>(ssl_->MBEDTLS_PRIVATE(conf)) = &local_conf_;
    }
    mbedtls_ssl_conf_verify(&local_conf_, &engine::verify_cb_trampoline, this);
  }

  // Maximum TLS record size (16KB payload + 1KB overhead).
  // Defined above inline now.

  // Perform a TLS handshake.
  want handshake(handshake_type type, boost::system::error_code& ec)
  {
    // The 'type' argument is not directly used by mbedtls_ssl_handshake,
    // as mbedTLS determines client/server role from the config.
    // However, it's part of the public API for consistency with OpenSSL backend.
    // We can ignore it here or use it for internal checks if needed.
    (void)type; // Suppress unused parameter warning
    return perform(&mbedtls_ssl_handshake, ec, nullptr);
  }

  // Perform a TLS shutdown (close_notify).
  want shutdown(boost::system::error_code& ec)
  {
    return perform(&mbedtls_ssl_close_notify, ec, nullptr);
  }

  // Read plaintext data from the TLS connection.
  want read(const boost::asio::mutable_buffer& data,
      boost::system::error_code& ec,
      std::size_t& bytes_transferred)
  {
    if (data.size() == 0)
    {
      ec = boost::system::error_code();
      return want_nothing;
    }
    std::size_t pending_before = output_size_;
    int result;
    do {
      result = mbedtls_ssl_read(ssl_.get(),
          static_cast<unsigned char*>(data.data()), data.size());
    }
#if defined(MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET)
    while (result == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET);
#else
    while (false);
#endif
    return map_result(result, pending_before, ec, &bytes_transferred);
  }

  // Write plaintext data to the TLS connection.
  want write(const boost::asio::const_buffer& data,
      boost::system::error_code& ec,
      std::size_t& bytes_transferred)
  {
    if (data.size() == 0)
    {
      ec = boost::system::error_code();
      return want_nothing;
    }
    std::size_t pending_before = output_size_;
    int result = mbedtls_ssl_write(ssl_.get(),
        static_cast<const unsigned char*>(data.data()), data.size());
    return map_result(result, pending_before, ec, &bytes_transferred);
  }

  // Get output data (ciphertext) from the engine to send to the transport.
  boost::asio::const_buffer get_output() const
  {
    return boost::asio::buffer(output_buf_.data(), output_size_);
  }

  // Consume output data after it has been written to the transport.
  void consume_output(std::size_t bytes)
  {
    std::size_t n = (std::min)(bytes, output_size_);
    if (n > 0)
    {
      if (n < output_size_)
        std::memmove(output_buf_.data(), output_buf_.data() + n,
            output_size_ - n);
      output_size_ -= n;
    }
  }

  // Prepare input buffer to read ciphertext from transport.
  boost::asio::mutable_buffer prepare_input()
  {
    std::size_t space = input_buf_.size() - (input_start_ + input_size_);
    // Compact if needed.
    if (space == 0 && input_start_ > 0)
    {
      std::memmove(input_buf_.data(), input_buf_.data() + input_start_,
          input_size_);
      input_start_ = 0;
      space = input_buf_.size() - input_size_;
    }

    // Grow if empty space remains non-existent or insufficient for MTU.
    if (space < initial_buffer_size && input_buf_.size() < max_tls_record_size)
    {
       std::size_t new_size = (std::min)(input_buf_.size() * 2, (std::size_t)max_tls_record_size);
       input_buf_.resize(new_size);
       space = input_buf_.size() - (input_start_ + input_size_);
    }

    return boost::asio::buffer(input_buf_.data() + input_start_ + input_size_,
        space);
  }

  // Commit input data read from the transport.
  void commit_input(std::size_t bytes)
  {
    std::size_t space = input_buf_.size() - (input_start_ + input_size_);
    std::size_t n = (std::min)(bytes, space);
    input_size_ += n;
  }

  std::size_t get_input_size() const
  {
    return input_size_;
  }

  bool set_session(const mbedtls_ssl_session* session)
  {
    return ::mbedtls_ssl_set_session(ssl_.get(), session) == 0;
  }

  // Map an error code (e.g., eof → stream_truncated when appropriate).
  const boost::system::error_code& map_error_code(
      boost::system::error_code& ec) const
  {
    if (ec != boost::asio::error::eof)
      return ec;

    // If there's pending output, the stream was truncated.
    if (output_size_ > 0)
    {
      ec = boost::asio::tls::error::make_error_code(
          boost::asio::tls::error::stream_truncated);
    }

    return ec;
  }

private:
  static int verify_cb_trampoline(void *ctx, mbedtls_x509_crt *crt,
      int depth, uint32_t *flags)
  {
    auto *eng = static_cast<engine*>(ctx);
    bool preverified = (*flags == 0);
    verify_context vctx(crt, depth, flags);
    if (eng && eng->verify_callback_)
    {
      if (!eng->verify_callback_(preverified, vctx))
        *flags |= MBEDTLS_X509_BADCERT_OTHER;
    }
    return 0;
  }

  // BIO send callback: mbedTLS calls this to output ciphertext.
  static int bio_send(void *ctx, const unsigned char *buf, size_t len)
  {
    auto *eng = static_cast<engine*>(ctx);
    std::size_t space = eng->output_buf_.size() - eng->output_size_;
    
    // Grow if mbedTLS is generating large blocks
    if (space < len && eng->output_buf_.size() < max_tls_record_size)
    {
      std::size_t new_size = (std::min)(eng->output_buf_.size() * 2, (std::size_t)max_tls_record_size);
      if (eng->output_size_ + len <= new_size) // Quick jump if writing chunk fits in exactly max size
      {
         eng->output_buf_.resize(new_size);
         space = eng->output_buf_.size() - eng->output_size_;
      }
    }

    if (space == 0)
      return MBEDTLS_ERR_SSL_WANT_WRITE;

    std::size_t n = (std::min)(len, space);
    std::memcpy(eng->output_buf_.data() + eng->output_size_, buf, n);
    eng->output_size_ += n;
    return static_cast<int>(n);
  }

  // BIO recv callback: mbedTLS calls this to consume ciphertext input.
  static int bio_recv(void *ctx, unsigned char *buf, size_t len)
  {
    auto *eng = static_cast<engine*>(ctx);
    if (eng->input_size_ == 0)
      return MBEDTLS_ERR_SSL_WANT_READ;
    std::size_t n = (std::min)(len, eng->input_size_);
    std::memcpy(buf, eng->input_buf_.data() + eng->input_start_, n);
    eng->input_start_ += n;
    eng->input_size_ -= n;
    return static_cast<int>(n);
  }

  // Perform a void-returning SSL operation (handshake, close_notify).
  // These functions have signature: int f(mbedtls_ssl_context*)
  want perform(int (*op)(mbedtls_ssl_context*),
      boost::system::error_code& ec,
      std::size_t* bytes_transferred)
  {
    std::size_t pending_before = output_size_;
    int result = op(ssl_.get());
    return map_result(result, pending_before, ec, bytes_transferred);
  }

  // Perform a read/write SSL operation.
  // These functions have signature: int f(mbedtls_ssl_context*, unsigned char*, size_t)
  want perform_rw(int (*op)(mbedtls_ssl_context*, unsigned char*, size_t),
      unsigned char* data, std::size_t length,
      boost::system::error_code& ec,
      std::size_t* bytes_transferred)
  {
    std::size_t pending_before = output_size_;
    int result = op(ssl_.get(), data, length);
    return map_result(result, pending_before, ec, bytes_transferred);
  }

  // Map mbedTLS return value to a want state + error code.
  want map_result(int result, std::size_t pending_before,
      boost::system::error_code& ec,
      std::size_t* bytes_transferred)
  {
    bool has_new_output = (output_size_ > pending_before);

    if (result == MBEDTLS_ERR_SSL_WANT_READ)
    {
      ec = boost::system::error_code();
      // Even on WANT_READ, there may be pending output to flush first
      // (e.g., client hello written, now need server hello).
      return has_new_output ? want_output_and_retry : want_input_and_retry;
    }

    if (result == MBEDTLS_ERR_SSL_WANT_WRITE)
    {
      ec = boost::system::error_code();
      return want_output_and_retry;
    }

    if (result == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY || result == 0)
    {
      // EOF / peer close.
      if (result == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY)
        ec = boost::asio::error::eof;
      else
        ec = boost::system::error_code();

      if (bytes_transferred)
        *bytes_transferred = 0;

      return has_new_output ? want_output : want_nothing;
    }

    if (result < 0)
    {
      // Error.
      boost::asio::tls::backend::mbedtls::error::map_native_error(ec, result);
      return has_new_output ? want_output : want_nothing;
    }

    // Success (result > 0 means bytes transferred for read/write).
    ec = boost::system::error_code();
    if (bytes_transferred)
      *bytes_transferred = static_cast<std::size_t>(result);

    return has_new_output ? want_output : want_nothing;
  }

  std::unique_ptr<mbedtls_ssl_context, ssl_deleter> ssl_;

  // Output buffer: ciphertext produced by mbedTLS, to be sent to transport.
  std::vector<unsigned char> output_buf_;
  std::size_t output_size_;

  // Input buffer: ciphertext received from transport, fed to mbedTLS.
  std::vector<unsigned char> input_buf_;
  std::size_t input_start_;
  std::size_t input_size_;
};

} // namespace mbedtls
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_BACKEND_MBEDTLS_ENGINE_HPP
