//
// tls/stream.hpp
// ~~~~~~~~~~~~~~
//
// Unified TLS Wrapper for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_STREAM_HPP
#define BOOST_ASIO_TLS_STREAM_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <memory>
#include <string>

#include <boost/asio/detail/config.hpp>

#include <boost/asio/async_result.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/error.hpp>
#include <boost/asio/detail/buffer_sequence_adapter.hpp>
#include <boost/asio/detail/handler_type_requirements.hpp>
#include <boost/asio/detail/non_const_lvalue.hpp>
#include <boost/asio/detail/noncopyable.hpp>
#include <boost/asio/detail/type_traits.hpp>
#include <boost/asio/detail/throw_error.hpp>

// Standard TLS traits dependencies
#include "boost/asio/tls/handshake_type.hpp"
#include "boost/asio/tls/detail/stream_core.hpp"
#include "boost/asio/tls/detail/handshake_op.hpp"
#include "boost/asio/tls/detail/shutdown_op.hpp"
#include "boost/asio/tls/detail/read_op.hpp"
#include "boost/asio/tls/detail/write_op.hpp"
#include "boost/asio/tls/detail/io.hpp"

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {


/// Provides stream-oriented functionality using TLS Backend traits.
/// Backend must be one of boost::asio::tls::backend::mbedtls_backend or
/// boost::asio::tls::backend::boringssl_backend (or a custom conforming struct).
/// Use the tls_mbedtls / tls_boringssl structs for convenient type aliases.
template <typename Stream, typename Backend>
class stream : private noncopyable
{
protected:
  boost::asio::io_context *ioc_;
  Stream next_layer_;
  typename Backend::context_type* tls_cfg_;

private:
  class initiate_async_handshake;
  class initiate_async_shutdown;
  class initiate_async_write_some;
  class initiate_async_read_some;

  std::unique_ptr<detail::stream_core<Backend>> core_;
  std::string tlsext_host_name_;

public:

  using Error_t = boost::system::error_code;
  using next_layer_type = typename remove_reference<Stream>::type;
  using lowest_layer_type = typename next_layer_type::lowest_layer_type;
  using executor_type = typename lowest_layer_type::executor_type;

  template <typename Arg>
  explicit stream(Arg& arg) 
    : ioc_(&arg), 
      next_layer_(arg), 
      tls_cfg_(nullptr)
  {
  }

#if defined(BOOST_ASIO_HAS_MOVE) || defined(__GXX_EXPERIMENTAL_CXX0X__)
  stream(stream&& other) noexcept
    : ioc_(other.ioc_),
      next_layer_(std::move(other.next_layer_)),
      tls_cfg_(other.tls_cfg_),
      core_(std::move(other.core_)),
      tlsext_host_name_(std::move(other.tlsext_host_name_))
  {
    if (core_) {
      core_->engine_.set_app_data(this);
    }
    
    // Invalidate source
    other.ioc_ = nullptr;
    other.tls_cfg_ = nullptr;
  }

  stream& operator=(stream&& other) noexcept
  {
    if (this != &other)
    {
      ioc_ = other.ioc_;
      next_layer_ = std::move(other.next_layer_);
      tls_cfg_ = other.tls_cfg_;
      core_ = std::move(other.core_);
      tlsext_host_name_ = std::move(other.tlsext_host_name_);

      if (core_) {
        core_->engine_.set_app_data(this);
      }

      // Invalidate source
      other.ioc_ = nullptr;
      other.tls_cfg_ = nullptr;
    }
    return *this;
  }
#endif

  ~stream() = default;

  void reset()
  {
    boost::system::error_code ec;
    reset(ec);
    boost::asio::detail::throw_error(ec, "reset");
  }

  void reset(Error_t& ec) BOOST_ASIO_NOEXCEPT
  {
    core_.reset();
    setup(tls_cfg_, tlsext_host_name_.empty() ? nullptr : tlsext_host_name_.c_str(), ec);
  }

  void setup(typename Backend::context_type* conf, const char* host, Error_t& ec) BOOST_ASIO_NOEXCEPT
  {
    if (!conf)
    {
      ec = boost::asio::error::make_error_code(boost::asio::error::invalid_argument);
      return;
    }

    tls_cfg_ = conf;
    if (host) tlsext_host_name_ = host;
    else tlsext_host_name_.clear();

    core_.reset(new detail::stream_core<Backend>(
        conf->native_handle(), next_layer_.lowest_layer().get_executor()));
        
    core_->engine_.set_app_data(this);

    if (host) {
      core_->engine_.set_tlsext_host_name(host, ec);
    }
  }

  template <typename VerifyCallback>
  void set_verify_callback(VerifyCallback callback)
  {
    if (core_) {
      core_->engine_.set_verify_callback(callback, tls_cfg_ ? tls_cfg_->native_handle() : nullptr);
    }
  }

  void set_tlsext_host_name(const std::string& name)
  {
    boost::system::error_code ec;
    set_tlsext_host_name(name, ec);
    boost::asio::detail::throw_error(ec, "set_tlsext_host_name");
  }

  void set_tlsext_host_name(const std::string& name, Error_t& ec)
  {
    tlsext_host_name_ = name;
    if (core_) {
      core_->engine_.set_tlsext_host_name(name, ec);
    }
  }

  stream<Stream, Backend>& get_io_stream() {
    return *this;
  }

  template<typename Iterator>
  void connect(Iterator endpoint_begin, Iterator endpoint_end,
      Error_t& ec) BOOST_ASIO_NOEXCEPT
  {
    // Don't reconstruct next_layer_ dynamically or custom socket options die.
    boost::asio::connect(next_layer_, endpoint_begin, endpoint_end, ec);
    if (!ec)
      (void)handshake(handshake_type::client, ec);
  }

  [[nodiscard]] bool is_open() const
  {
    return next_layer_.lowest_layer().is_open();
  }

  executor_type get_executor() BOOST_ASIO_NOEXCEPT
  {
    return next_layer_.lowest_layer().get_executor();
  }

  auto get_native_handle()
  {
    return core_ ? core_->engine_.native_handle() : nullptr;
  }

  const next_layer_type& next_layer() const { return next_layer_; }
  next_layer_type& next_layer() { return next_layer_; }
  lowest_layer_type& lowest_layer() { return next_layer_.lowest_layer(); }
  const lowest_layer_type& lowest_layer() const { return next_layer_.lowest_layer(); }

  void handshake(handshake_type type)
  {
    boost::system::error_code ec;
    handshake(type, ec);
    boost::asio::detail::throw_error(ec, "handshake");
  }

  [[nodiscard]] boost::system::error_code handshake(handshake_type type, boost::system::error_code& ec) BOOST_ASIO_NOEXCEPT
  {
    detail::io(next_layer_, *core_, detail::handshake_op(type), ec);
    return ec;
  }

  template <typename HandshakeToken>
  auto async_handshake(handshake_type type, HandshakeToken&& token)
    -> decltype(
      async_initiate<HandshakeToken,
        void (boost::system::error_code)>(
          declval<initiate_async_handshake>(), token, type))
  {
    return async_initiate<HandshakeToken,
      void (boost::system::error_code)>(
        initiate_async_handshake(this), token, type);
  }

  void shutdown()
  {
    boost::system::error_code ec;
    shutdown(ec);
    boost::asio::detail::throw_error(ec, "shutdown");
  }

  [[nodiscard]] boost::system::error_code shutdown(Error_t& ec) BOOST_ASIO_NOEXCEPT
  {
    detail::io(next_layer_, *core_, detail::shutdown_op(), ec);
    return ec;
  }

  template <typename ShutdownToken>
  auto async_shutdown(ShutdownToken&& token)
    -> decltype(
      async_initiate<ShutdownToken,
        void (boost::system::error_code)>(
          declval<initiate_async_shutdown>(), token))
  {
    return async_initiate<ShutdownToken,
      void (boost::system::error_code)>(
        initiate_async_shutdown(this), token);
  }

  template <typename Session>
  bool set_session(Session* session)
  {
    if (!core_) return false;
    return core_->engine_.set_session(session);
  }

  template <typename ConstBufferSequence>
  std::size_t write_some(const ConstBufferSequence& buffers)
  {
    boost::system::error_code ec;
    std::size_t n = write_some(buffers, ec);
    boost::asio::detail::throw_error(ec, "write_some");
    return n;
  }

  template <typename ConstBufferSequence>
  std::size_t write_some(const ConstBufferSequence& buffers, Error_t& ec)
  {
    return detail::io(next_layer_, *core_,
        detail::write_op<ConstBufferSequence>(buffers), ec);
  }

  template <typename ConstBufferSequence, typename WriteToken>
  auto async_write_some(const ConstBufferSequence& buffers, WriteToken&& token)
    -> decltype(
      async_initiate<WriteToken,
        void (boost::system::error_code, std::size_t)>(
          declval<initiate_async_write_some>(), token, buffers))
  {
    return async_initiate<WriteToken,
      void (boost::system::error_code, std::size_t)>(
        initiate_async_write_some(this), token, buffers);
  }

  template <typename MutableBufferSequence>
  std::size_t read_some(const MutableBufferSequence& buffers)
  {
    boost::system::error_code ec;
    std::size_t n = read_some(buffers, ec);
    boost::asio::detail::throw_error(ec, "read_some");
    return n;
  }

  template <typename MutableBufferSequence>
  std::size_t read_some(const MutableBufferSequence& buffers, Error_t& ec)
  {
    return detail::io(next_layer_, *core_,
        detail::read_op<MutableBufferSequence>(buffers), ec);
  }

  template <typename MutableBufferSequence, typename ReadToken>
  auto async_read_some(const MutableBufferSequence& buffers, ReadToken&& token)
    -> decltype(
      async_initiate<ReadToken,
        void (boost::system::error_code, std::size_t)>(
          declval<initiate_async_read_some>(), token, buffers))
  {
    return async_initiate<ReadToken,
      void (boost::system::error_code, std::size_t)>(
        initiate_async_read_some(this), token, buffers);
  }

private:
  class initiate_async_handshake
  {
  public:
    using executor_type = typename stream::executor_type;

    explicit initiate_async_handshake(stream* self) : self_(self) {}

    executor_type get_executor() const noexcept { return self_->get_executor(); }

    template <typename HandshakeHandler>
    void operator()(HandshakeHandler&& handler, handshake_type type) const
    {
      boost::asio::detail::non_const_lvalue<HandshakeHandler> handler2(handler);
      detail::async_io(self_->next_layer_, *self_->core_,
          detail::handshake_op(type), handler2.value);
    }

  private:
    stream* self_;
  };

  class initiate_async_shutdown
  {
  public:
    using executor_type = typename stream::executor_type;

    explicit initiate_async_shutdown(stream* self) : self_(self) {}

    executor_type get_executor() const noexcept { return self_->get_executor(); }

    template <typename ShutdownHandler>
    void operator()(ShutdownHandler&& handler) const
    {
      boost::asio::detail::non_const_lvalue<ShutdownHandler> handler2(handler);
      detail::async_io(self_->next_layer_, *self_->core_,
          detail::shutdown_op(), handler2.value);
    }

  private:
    stream* self_;
  };

  class initiate_async_write_some
  {
  public:
    using executor_type = typename stream::executor_type;

    explicit initiate_async_write_some(stream* self) : self_(self) {}

    executor_type get_executor() const noexcept { return self_->get_executor(); }

    template <typename WriteHandler, typename ConstBufferSequence>
    void operator()(WriteHandler&& handler, const ConstBufferSequence& buffers) const
    {
      boost::asio::detail::non_const_lvalue<WriteHandler> handler2(handler);
      detail::async_io(self_->next_layer_, *self_->core_,
          detail::write_op<ConstBufferSequence>(buffers), handler2.value);
    }

  private:
    stream* self_;
  };

  class initiate_async_read_some
  {
  public:
    using executor_type = typename stream::executor_type;

    explicit initiate_async_read_some(stream* self) : self_(self) {}

    executor_type get_executor() const noexcept { return self_->get_executor(); }

    template <typename ReadHandler, typename MutableBufferSequence>
    void operator()(ReadHandler&& handler, const MutableBufferSequence& buffers) const
    {
      boost::asio::detail::non_const_lvalue<ReadHandler> handler2(handler);
      detail::async_io(self_->next_layer_, *self_->core_,
          detail::read_op<MutableBufferSequence>(buffers), handler2.value);
    }

  private:
    stream* self_;
  };
};

} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_STREAM_HPP
