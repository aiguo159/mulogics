//
// tls/backend/mbedtls.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~
//
// API Compatible mbedTLS backend traits for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_BACKEND_MBEDTLS_HPP
#define BOOST_ASIO_TLS_BACKEND_MBEDTLS_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include "boost/asio/tls/backend/mbedtls/conf_ctxt.hpp"
#include "boost/asio/tls/backend/mbedtls/engine.hpp"
#include "boost/asio/tls/backend/mbedtls/error.hpp"
#include "boost/asio/tls/backend/mbedtls/verify_context.hpp"
#include "boost/asio/tls/backend/mbedtls/rfc2818_verification.hpp"
#include "boost/asio/tls/backend/mbedtls/ca_cert_loader.hpp"
#include "boost/asio/tls/backend_id.hpp"

namespace boost {
namespace asio {
namespace tls {
namespace backend {

struct mbedtls_backend {
  using context_type         = mbedtls::conf_ctxt;
  using engine_type          = mbedtls::engine;
  using verify_context       = mbedtls::verify_context;
  using rfc2818_verification = mbedtls::rfc2818_verification;
  using ca_cert_loader       = mbedtls::ca_cert_loader;

  using backend_type = mbedtls_backend;
  static constexpr boost::asio::tls::backend_id backend = boost::asio::tls::backend_id::mbedtls;
  static constexpr const char* name = "MbedTLS";
};

} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#endif // BOOST_ASIO_TLS_BACKEND_MBEDTLS_HPP
