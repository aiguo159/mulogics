//
// tls/backend/mbedtls/types.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//
// mbedTLS type declarations and header aggregation for the
// boost/asio/tls mbedTLS backend.
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef BOOST_ASIO_TLS_BACKEND_MBEDTLS_TYPES_HPP
#define BOOST_ASIO_TLS_BACKEND_MBEDTLS_TYPES_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#if !defined(MBEDTLS_CONFIG_FILE)
//#include "mbedtls/config.h"
#else
#include MBEDTLS_CONFIG_FILE
#endif

#include "mbedtls/entropy.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/error.h"
#include "mbedtls/net_sockets.h"
#include "mbedtls/ssl.h"
#include "mbedtls/x509.h"
#include "mbedtls/x509_crt.h"

#include <cstdint>

namespace boost {
namespace asio {
namespace tls {

/// TLS endpoint role: client or server.
enum endpoint_type
{
  /// TLS client.
  tls_client = MBEDTLS_SSL_IS_CLIENT,  // mbedtls/ssl.h

  /// TLS server.
  tls_server = MBEDTLS_SSL_IS_SERVER,  // mbedtls/ssl.h

  unknown = MBEDTLS_SSL_IS_SERVER + 1
};

using native_tls_ctxt_type = mbedtls_ssl_context;

namespace detail {

#define BATLS_CONF_ MBEDTLS_PRIVATE(conf)
#define BATLS_ENDPOINT_ MBEDTLS_PRIVATE(endpoint)

inline endpoint_type tls_endpoint_type(const native_tls_ctxt_type *tls_ctxt)
{
  return (tls_ctxt && tls_ctxt->BATLS_CONF_) ?
      (endpoint_type)tls_ctxt->BATLS_CONF_->BATLS_ENDPOINT_ : endpoint_type::unknown;
}

#undef BATLS_CONF_
#undef BATLS_ENDPOINT_

} // namespace detail

} // namespace tls
} // namespace asio
} // namespace boost

#endif // BOOST_ASIO_TLS_BACKEND_MBEDTLS_TYPES_HPP
