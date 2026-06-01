//
// bsl/context.hpp
// ~~~~~~~~~~~~~~~
//
// API Compatible BoringSSL wrapper for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_BACKEND_BORINGSSL_CONTEXT_HPP
#define BOOST_ASIO_TLS_BACKEND_BORINGSSL_CONTEXT_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/asio/detail/noncopyable.hpp>
#include <boost/asio/detail/throw_error.hpp>
#include "boost/asio/tls/backend/boringssl/error.hpp"

#include <openssl/ssl.h>
#include <openssl/err.h>

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace boringssl {

/// Configuration context that defines a single TLS "tenant" or profile.
class context {
public:

  enum method
  {
    sslv23 = 0, // General-purpose TLS (SSLv3 through TLSv1.3 negotiated)
    tls = 1,
    tls_client = 2,
    tls_server = 3
  };

  enum verify_mode
  {
    verify_none = SSL_VERIFY_NONE,
    verify_peer = SSL_VERIFY_PEER,
    verify_fail_if_no_peer_cert = SSL_VERIFY_FAIL_IF_NO_PEER_CERT,
    verify_client_once = SSL_VERIFY_CLIENT_ONCE
  };

  using native_handle_type = SSL_CTX*;

  /// Constructor creates the underlying SSL_CTX.
  explicit context(method m)
  {
    const SSL_METHOD* ssl_method = nullptr;
    switch (m)
    {
      case tls_client: ssl_method = TLS_client_method(); break;
      case tls_server: ssl_method = TLS_server_method(); break;
      default: ssl_method = TLS_method(); break;
    }

    handle_ = ::SSL_CTX_new(ssl_method);
    if (!handle_)
    {
      boost::system::error_code ec;
      boost::asio::tls::backend::boringssl::detail::map_native_error(ec);
      boost::asio::detail::throw_error(ec, "context");
    }
  }

#if defined(BOOST_ASIO_HAS_MOVE) || defined(__GXX_EXPERIMENTAL_CXX0X__)
  context(context&& other)
    : handle_(other.handle_)
  {
    other.handle_ = nullptr;
  }

  context& operator=(context&& other)
  {
    if (this != &other)
    {
      if (handle_)
        ::SSL_CTX_free(handle_);
      handle_ = other.handle_;
      other.handle_ = nullptr;
    }
    return *this;
  }
#endif

  ~context()
  {
    if (handle_)
      ::SSL_CTX_free(handle_);
  }

  /// Get the underlying native context.
  native_handle_type native_handle()
  {
    return handle_;
  }

  /// Set the default verify paths for CA certificates.
  void set_default_verify_paths()
  {
    boost::system::error_code ec;
    set_default_verify_paths(ec);
    boost::asio::detail::throw_error(ec, "set_default_verify_paths");
  }

  void set_default_verify_paths(boost::system::error_code& ec)
  {
    if (::SSL_CTX_set_default_verify_paths(handle_) != 1) {
      boost::asio::tls::backend::boringssl::detail::map_native_error(ec);
    } else {
      ec = boost::system::error_code();
    }
  }

  /// Add a CA certificate to the trust store (from memory buffer).
  void add_certificate_authority(const boost::asio::const_buffer& ca,
                                 boost::system::error_code& ec)
  {
    ::X509* cert = nullptr;
    const unsigned char* p = static_cast<const unsigned char*>(ca.data());
    cert = ::d2i_X509(nullptr, &p, static_cast<long>(ca.size()));
    if (!cert)
    {
      // Try PEM decoding if DER fails
      ::BIO* bio = ::BIO_new_mem_buf(ca.data(), static_cast<int>(ca.size()));
      if (bio) {
        cert = ::PEM_read_bio_X509(bio, nullptr, nullptr, nullptr);
        ::BIO_free(bio);
      }
    }

    if (cert)
    {
      ::X509_STORE* store = ::SSL_CTX_get_cert_store(handle_);
      if (::X509_STORE_add_cert(store, cert) != 1) {
        boost::asio::tls::backend::boringssl::detail::map_native_error(ec);
      } else {
        ec = boost::system::error_code();
      }
      ::X509_free(cert);
    }
    else
    {
      // Neither DER nor PEM decoding worked. Note the failure.
      // Drain any remaining BoringSSL decoding spam from the thread-local error queue
      // so it doesn't artificially surface inside subsequent `map_native_error` calls.
      ::ERR_clear_error();
      ec = boost::asio::tls::backend::boringssl::error::unspecified_engine_error;
    }
  }

  /// Set the verification mode.
  void set_verify_mode(int v)
  {
    boost::system::error_code ec;
    set_verify_mode(v, ec);
    boost::asio::detail::throw_error(ec, "set_verify_mode");
  }

  void set_verify_mode(int v, boost::system::error_code& ec)
  {
    ::SSL_CTX_set_verify(handle_, v, ::SSL_CTX_get_verify_callback(handle_));
    ec = boost::system::error_code();
  }

private:
  SSL_CTX* handle_;
};

} // namespace boringssl
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_BACKEND_BORINGSSL_CONTEXT_HPP
