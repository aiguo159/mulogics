//
// tls/x509_cert_ctxt.hpp
// ~~~~~~~~~~~~~~~~~~~~
//
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef BOOST_ASIO_TLS_BACKEND_MBEDTLS_X509_CERT_CTXT_HPP
#define BOOST_ASIO_TLS_BACKEND_MBEDTLS_X509_CERT_CTXT_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>
#include <boost/asio/detail/noncopyable.hpp>
#include <mutex>

#include "boost/asio/tls/backend/mbedtls/error.hpp"
#include "boost/asio/tls/backend/mbedtls/types.hpp"

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace mbedtls {

/// Configuration context that can be shared across multiple TLS sessions.
// @todo: move native tls lib dependent code to impl file.
class x509_cert_ctxt : private noncopyable {
public:

  using native_x509_crt_ctxt = mbedtls_x509_crt;

  explicit x509_cert_ctxt()
  {
    mbedtls_x509_crt_init(&cacert_);
  }

  ~x509_cert_ctxt()
  {
    mbedtls_x509_crt_free(&cacert_);
  }

  native_x509_crt_ctxt *get_native_x509_crt_ctxt()
  { return &cacert_; }

  const native_x509_crt_ctxt *get_native_x509_crt_ctxt() const
  { return &cacert_; }

  // @todo: move to ipp file.
  /// Add a CA cert.
  /// @param buf cert in pem format.
  /// @param len length of buf.
  /// @return number of cert added (1 if cert is added, 0 if cert is skipped),
  ///   or < 0 to indicate error.
  int add_ca_cert(const void *buf, size_t len) BOOST_ASIO_NOEXCEPT
  {
    std::lock_guard<std::mutex> lock(mutex_);
    int ret = mbedtls_x509_crt_parse(&cacert_, (const unsigned char*)buf, len);
    return ret < 0 ? ret : ((ret == 0) ? 1 : 0);
  }

  // @todo: move to ipp file.
  /// Add a CA cert from file.
  /// @param path cert file in pem format.
  /// @return number of cert added (1 if cert is added, 0 if cert is skipped),
  ///   or < 0 to indicate error.
  int add_ca_cert(const char *path, boost::system::error_code& ec)
      BOOST_ASIO_NOEXCEPT
  {
    std::lock_guard<std::mutex> lock(mutex_);
    int ret = mbedtls_x509_crt_parse_file(&cacert_, path);
    if (ret < 0) {
      ec = asio::error::make_error_code((asio::error::tls_errors)ret);
    }
    return ret < 0 ? ret : ((ret == 0) ? 1 : 0);
  }

private:

  std::mutex mutex_;
  native_x509_crt_ctxt cacert_;

};

} // namespace mbedtls
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_BACKEND_MBEDTLS_X509_CERT_CTXT_HPP
