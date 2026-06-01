//
// tls/backend/boringssl.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~~~
//
// API Compatible BoringSSL backend traits for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_BACKEND_BORINGSSL_HPP
#define BOOST_ASIO_TLS_BACKEND_BORINGSSL_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include "boost/asio/tls/backend/boringssl/context.hpp"
#include "boost/asio/tls/backend/boringssl/engine.hpp"
#include "boost/asio/tls/backend/boringssl/error.hpp"
#include "boost/asio/tls/backend/boringssl/verify_context.hpp"
#include "boost/asio/tls/backend/boringssl/rfc2818_verification.hpp"
#include "boost/asio/tls/backend/boringssl/ca_cert_loader.hpp"
#include "boost/asio/tls/backend_id.hpp"

namespace boost {
namespace asio {
namespace tls {
namespace backend {

struct boringssl_backend {
  using context_type         = boringssl::context;
  using engine_type          = boringssl::detail::engine;
  using verify_context       = boringssl::verify_context;
  using rfc2818_verification = boringssl::rfc2818_verification;
  using ca_cert_loader       = boringssl::ca_cert_loader;

  using backend_type = boringssl_backend;
  static constexpr boost::asio::tls::backend_id backend = boost::asio::tls::backend_id::boringssl;
  static constexpr const char* name = "BoringSSL";
};

} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#endif // BOOST_ASIO_TLS_BACKEND_BORINGSSL_HPP
