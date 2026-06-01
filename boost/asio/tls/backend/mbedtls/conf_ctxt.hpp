//
// tls/conf_ctxt.hpp
// ~~~~~~~~~~~~~~~~~~~~
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef BOOST_ASIO_TLS_BACKEND_MBEDTLS_CONF_CTXT_HPP
#define BOOST_ASIO_TLS_BACKEND_MBEDTLS_CONF_CTXT_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <cstring>
#include <string>
#include <chrono>
#include <thread>
#include <functional>

#include <boost/asio/detail/config.hpp>
#include <boost/asio/detail/noncopyable.hpp>

#include "boost/asio/tls/backend/mbedtls/types.hpp"
#include "boost/asio/tls/backend/mbedtls/x509_cert_ctxt.hpp"

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace mbedtls {

/// Configuration context that can be shared across multiple TLS sessions.
// @todo: move native tls lib dependent code to impl file.
class conf_ctxt : private noncopyable {
public:

  enum verify_mode
  {
    verify_none = MBEDTLS_SSL_VERIFY_NONE,
    verify_optional = MBEDTLS_SSL_VERIFY_OPTIONAL,
    verify_must = MBEDTLS_SSL_VERIFY_REQUIRED
  };

  enum ssl_conf_preset
  {
    preset_default = MBEDTLS_SSL_PRESET_DEFAULT, // mbedtls/ssl.h
    preset_suiteb = MBEDTLS_SSL_PRESET_SUITEB  // // mbedtls/ssl.h, NSA Suite B
  };

  using ssl_config        = mbedtls_ssl_config;
  using native_handle_type = mbedtls_ssl_config*;

  /// Type of function to pass to underlying mbedtls layer to print out
  /// debug messages (on error, etc.).
  using tls_dbg_fn = void(void* ctxt, int level, const char* file, int line, const char* msg);

  conf_ctxt() : initialized_(false)
  {
    memset(&entropy_, 0, sizeof(entropy_));
    memset(&ctr_drbg_, 0, sizeof(ctr_drbg_));
    memset(&conf_, 0, sizeof(conf_));
  }

  /// @param read_timeout_ms read timeout in milli-seconds. If non-0,
  ///   blocking read will block for that much time; if 0, blocking read
  ///   will block forever or until error occurs.
  inline bool setup(endpoint_type md, verify_mode v_mode,
      uint32_t read_timeout_ms=0,
      const char *custom_str="boost::asio::tls",
      ssl_conf_preset ssl_ps=preset_default)
  {
    if (setup(md, v_mode, custom_str, ssl_ps))
    {
      if (read_timeout_ms > 0)
      {
        mbedtls_ssl_conf_read_timeout(&conf_, read_timeout_ms);
      }
      return true;
    }
    else
    {
      return false;
    }
  }

  ~conf_ctxt()
  {
    if (initialized_)
    {
      mbedtls_ssl_config_free(&conf_);
      mbedtls_ctr_drbg_free(&ctr_drbg_);
      mbedtls_entropy_free(&entropy_);
    }
  }

  /// Set debug print function.
  /// @param ctxt context to pass to dbg_fn.
  /// @param dbg_fn debug print function.
  void set_dbg_fn(void *ctxt, tls_dbg_fn *dbg_fn)
  {
    mbedtls_ssl_conf_dbg(&conf_, dbg_fn, ctxt);
  }

  /// Add a CA cert to this context's trust store.
  /// @param buf cert in pem format.
  /// @param len length of buf.
  /// @return number of certs added, or < 0 to indicate error.
  int add_ca_cert(const void *buf, size_t len) BOOST_ASIO_NOEXCEPT
  {
    return cacert_.add_ca_cert(buf, len);
  }

  /// Add a CA cert from file to this context's trust store.
  /// @param path cert file in pem format.
  /// @return number of certs added, or < 0 to indicate error.
  int add_ca_cert(const char *path, boost::system::error_code& ec)
      BOOST_ASIO_NOEXCEPT
  {
    return cacert_.add_ca_cert(path, ec);
  }

  /// @return A pointer to the underlying linked list of certificates 
  /// stored in this configuration context.
  x509_cert_ctxt::native_x509_crt_ctxt* get_native_ca_chain()
  {
    return cacert_.get_native_x509_crt_ctxt();
  }

  const x509_cert_ctxt::native_x509_crt_ctxt* get_native_ca_chain() const
  {
    return cacert_.get_native_x509_crt_ctxt();
  }

  ssl_config *get_ssl_conf()
  { return &conf_; }

  const ssl_config *get_ssl_conf() const
  { return &conf_; }
  
  native_handle_type native_handle()
  { return &conf_; }

private:

  x509_cert_ctxt cacert_; // Owns this context's isolated CA trust paths
  mbedtls_entropy_context entropy_;
  mbedtls_ctr_drbg_context ctr_drbg_;
  mbedtls_ssl_config conf_;
  bool initialized_;

  bool setup(endpoint_type md, verify_mode v_mode,
      const char *custom_str, ssl_conf_preset ssl_ps)
  {
    if (initialized_) return true;

    mbedtls_ssl_config_init(&conf_);
    mbedtls_ctr_drbg_init(&ctr_drbg_);
    mbedtls_entropy_init(&entropy_);

    std::string pers(custom_str ? custom_str : "");
    pers.append(reinterpret_cast<const char*>(this), sizeof(this));
    
    auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    pers.append(reinterpret_cast<const char*>(&now), sizeof(now));
    
    auto tid_hash = std::hash<std::thread::id>()(std::this_thread::get_id());
    pers.append(reinterpret_cast<const char*>(&tid_hash), sizeof(tid_hash));

    if (mbedtls_ctr_drbg_seed(&ctr_drbg_, mbedtls_entropy_func, &entropy_,
        (const unsigned char *)pers.data(), pers.size()) != 0)
    {
      mbedtls_ssl_config_free(&conf_);
      mbedtls_ctr_drbg_free(&ctr_drbg_);
      mbedtls_entropy_free(&entropy_);
      return false;
    }

    if (mbedtls_ssl_config_defaults(&conf_, md, MBEDTLS_SSL_TRANSPORT_STREAM,
        ssl_ps) != 0)
    {
      mbedtls_ssl_config_free(&conf_);
      mbedtls_ctr_drbg_free(&ctr_drbg_);
      mbedtls_entropy_free(&entropy_);
      return false;
    }

    mbedtls_ssl_conf_authmode(&conf_, v_mode);
    mbedtls_ssl_conf_ca_chain(&conf_, cacert_.get_native_x509_crt_ctxt(), NULL);
    mbedtls_ssl_conf_rng(&conf_, mbedtls_ctr_drbg_random, &ctr_drbg_);

    initialized_ = true;
    return true;
  }
};

} // namespace mbedtls
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif  // BOOST_ASIO_TLS_BACKEND_MBEDTLS_CONF_CTXT_HPP
