//
// bsl/detail/engine.hpp
// ~~~~~~~~~~~~~~~~~~~~~
//
// API Compatible BoringSSL wrapper for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_BACKEND_BORINGSSL_DETAIL_ENGINE_HPP
#define BOOST_ASIO_TLS_BACKEND_BORINGSSL_DETAIL_ENGINE_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/asio/detail/throw_error.hpp>
#include <memory>
#include "boost/asio/tls/backend/boringssl/error.hpp"
#include "boost/asio/tls/handshake_type.hpp"
#include "boost/asio/tls/error.hpp"
#include <boost/asio/error.hpp>

#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/bio.h>

#include "boost/asio/tls/backend/boringssl/verify_context.hpp"

#include <functional>

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace boringssl {
namespace detail {

class engine
{
public:
  enum want
  {
    // The engine wants more data to be read from network.
    want_input_and_retry = -2,
    
    // The engine wants to send data to network before continuing.
    want_output_and_retry = -1,
    
    // Nothing more to do.
    want_nothing = 0,
    
    // The engine generated final data to send.
    want_output = 1
  };

  // 17KB TLS Record MTU boundary
  enum { max_tls_record_size = 17 * 1024 };

  inline static std::size_t initial_buffer_size = 1536;

  explicit engine(SSL_CTX* ctx)
    : output_buf_(initial_buffer_size),
      output_size_(0),
      input_buf_(initial_buffer_size),
      input_start_(0),
      input_size_(0)
  {
    ssl_.reset(::SSL_new(ctx));
    if (!ssl_)
    {
      boost::system::error_code ec;
      boost::asio::tls::backend::boringssl::detail::map_native_error(ec);
      boost::asio::detail::throw_error(ec, "engine");
    }

    BIO* internal_bio = nullptr;
    BIO* network_bio = nullptr;
    ::BIO_new_bio_pair(&internal_bio, max_tls_record_size,
                       &network_bio, max_tls_record_size);

    network_bio_.reset(network_bio);
    ::SSL_set_bio(ssl_.get(), internal_bio, internal_bio);
  }

  void set_ssl_context(SSL_CTX* ctx)
  {
    // Normally used when 'stream' is moved. Nothing strictly needed for the internal
    // context switch once SSL is instantiated, but kept for interface parity.
    ::SSL_set_SSL_CTX(ssl_.get(), ctx);
  }

  SSL* native_handle()
  {
    return ssl_.get();
  }

  enum class OpType { Handshake, Shutdown, Read, Write };

  want handshake(handshake_type type, boost::system::error_code& ec)
  {
    if (type == handshake_type::client)
      ::SSL_set_connect_state(ssl_.get());
    else
      ::SSL_set_accept_state(ssl_.get());

    return perform(OpType::Handshake, nullptr, 0, ec, nullptr);
  }

  want shutdown(boost::system::error_code& ec)
  {
    return perform(OpType::Shutdown, nullptr, 0, ec, nullptr);
  }

  want read(const boost::asio::mutable_buffer& data,
            boost::system::error_code& ec,
            std::size_t& bytes_transferred)
  {
    if (data.size() == 0) {
      ec = boost::system::error_code();
      return want_nothing;
    }

    return perform(OpType::Read, data.data(), data.size(), ec, &bytes_transferred);
  }

  want write(const boost::asio::const_buffer& data,
             boost::system::error_code& ec,
             std::size_t& bytes_transferred)
  {
    if (data.size() == 0) {
      ec = boost::system::error_code();
      return want_nothing;
    }

    return perform(OpType::Write, const_cast<void*>(data.data()), data.size(), ec, &bytes_transferred);
  }

  boost::asio::const_buffer get_output() const
  {
    return boost::asio::buffer(output_buf_.data(), output_size_);
  }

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

  boost::asio::mutable_buffer prepare_input()
  {
    std::size_t space = input_buf_.size() - (input_start_ + input_size_);
    if (space == 0 && input_start_ > 0)
    {
      std::memmove(input_buf_.data(), input_buf_.data() + input_start_,
          input_size_);
      input_start_ = 0;
      space = input_buf_.size() - input_size_;
    }

    if (space < initial_buffer_size && input_buf_.size() < max_tls_record_size)
    {
       std::size_t new_size = (std::min)(input_buf_.size() * 2, (std::size_t)max_tls_record_size);
       input_buf_.resize(new_size);
       space = input_buf_.size() - (input_start_ + input_size_);
    }

    return boost::asio::buffer(input_buf_.data() + input_start_ + input_size_, space);
  }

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

  bool set_session(SSL_SESSION* session)
  {
    return ::SSL_set_session(ssl_.get(), session) == 1;
  }

  const boost::system::error_code& map_error_code(
      boost::system::error_code& ec) const
  {
    if (ec != boost::asio::error::eof)
      return ec;

    if (::BIO_ctrl_pending(network_bio_.get()) > 0)
    {
      ec = boost::asio::tls::error::make_error_code(
          boost::asio::tls::error::stream_truncated);
    }
    return ec;
  }

  void set_app_data(void* data)
  {
    SSL_set_app_data(ssl_.get(), data);
  }

  void set_tlsext_host_name(const std::string& name, boost::system::error_code& ec)
  {
    if (!::SSL_set_tlsext_host_name(ssl_.get(), name.c_str()))
      boost::asio::tls::backend::boringssl::detail::map_native_error(ec);
    else
      ec = boost::system::error_code();
  }

  template <typename VerifyCallback, typename ContextNativeHandle = void*>
  void set_verify_callback(VerifyCallback callback, ContextNativeHandle = nullptr)
  {
    verify_callback_ = callback;
    ::SSL_set_verify(ssl_.get(), ::SSL_get_verify_mode(ssl_.get()), &engine::verify_cb_trampoline);
  }

private:
  static int verify_cb_trampoline(int preverified, X509_STORE_CTX* ctx)
  {
    SSL* ssl = static_cast<SSL*>(::X509_STORE_CTX_get_ex_data(ctx, ::SSL_get_ex_data_X509_STORE_CTX_idx()));
    auto* eng = static_cast<engine*>(SSL_get_app_data(ssl));
    
    if (eng && eng->verify_callback_)
    {
      boost::asio::tls::backend::boringssl::verify_context verify_ctx(ctx);
      return eng->verify_callback_(preverified != 0, verify_ctx) ? 1 : 0;
    }
    return preverified;
  }

  want perform(OpType op,
               void* data, std::size_t length,
               boost::system::error_code& ec,
               std::size_t* bytes_transferred)
  {
    if (input_size_ > 0)
    {
      int written = ::BIO_write(network_bio_.get(), input_buf_.data() + input_start_,
                                static_cast<int>(input_size_));
      if (written > 0)
      {
        input_start_ += written;
        input_size_ -= written;
      }
    }

    std::size_t pending_before = output_size_;
    ::ERR_clear_error();

    int result;
    if (op == OpType::Handshake)
      result = ::SSL_do_handshake(ssl_.get());
    else if (op == OpType::Shutdown)
      result = ::SSL_shutdown(ssl_.get());
    else if (op == OpType::Read)
      result = ::SSL_read(ssl_.get(), data, static_cast<int>(length));
    else // write
      result = ::SSL_write(ssl_.get(), data, static_cast<int>(length));

    int pending = ::BIO_ctrl_pending(network_bio_.get());
    if (pending > 0)
    {
      std::size_t space = output_buf_.size() - output_size_;
      if (space < static_cast<std::size_t>(pending))
      {
        std::size_t new_size = output_buf_.size() * 2 + pending;
        if (new_size > max_tls_record_size * 2) new_size = max_tls_record_size * 2;
        output_buf_.resize((std::max)(output_buf_.size(), new_size));
        space = output_buf_.size() - output_size_;
      }
      int read_bytes = ::BIO_read(network_bio_.get(), output_buf_.data() + output_size_,
                                  static_cast<int>(space));
      if (read_bytes > 0)
        output_size_ += read_bytes;
    }

    std::size_t pending_after = output_size_;
    bool has_new_output = (pending_after > pending_before);

    if (result > 0)
    {
      ec = boost::system::error_code();
      if (bytes_transferred)
        *bytes_transferred = static_cast<std::size_t>(result);
      return has_new_output ? want_output : want_nothing;
    }
    else if (result == 0)
    {
      // Connection closed cleanly
      int ssl_err = ::SSL_get_error(ssl_.get(), result);
      if (ssl_err == SSL_ERROR_ZERO_RETURN)
        ec = boost::asio::error::eof;
      else
        boost::asio::tls::backend::boringssl::detail::map_native_error(ec);
        
      if (bytes_transferred)
        *bytes_transferred = 0;
        
      return has_new_output ? want_output : want_nothing;
    }
    else
    {
      int ssl_err = ::SSL_get_error(ssl_.get(), result);

      if (ssl_err == SSL_ERROR_WANT_READ)
      {
        ec = boost::system::error_code();
        return has_new_output ? want_output_and_retry : want_input_and_retry;
      }
      else if (ssl_err == SSL_ERROR_WANT_WRITE)
      {
        ec = boost::system::error_code();
        return want_output_and_retry;
      }
      else
      {
        boost::asio::tls::backend::boringssl::detail::map_native_error(ec);
        return has_new_output ? want_output : want_nothing;
      }
    }
  }

  struct bio_deleter { void operator()(BIO* b) const { ::BIO_free(b); } };
  struct ssl_deleter { void operator()(SSL* s) const { ::SSL_free(s); } };

  std::unique_ptr<SSL, ssl_deleter> ssl_;
  std::unique_ptr<BIO, bio_deleter> network_bio_;

  std::vector<unsigned char> output_buf_;
  std::size_t output_size_;
  std::vector<unsigned char> input_buf_;
  std::size_t input_start_;
  std::size_t input_size_;
  
  std::function<bool(bool, boost::asio::tls::backend::boringssl::verify_context&)> verify_callback_;
};

} // namespace detail
} // namespace boringssl
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_BACKEND_BORINGSSL_DETAIL_ENGINE_HPP
