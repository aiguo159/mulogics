//
// asio/tls_mbedtls.hpp
// ~~~~~~~~~~~~~~~~~~~~
//
// Convenience header: pulls in the mbedTLS backend and exposes a
// self-contained tag struct `boost::asio::tls_mbedtls`.
//
// Typical usage:
//
//   #include "boost/asio/tls_mbedtls.hpp"
//   using tls = boost::asio::tls_mbedtls;
//
//   tls::context  ctx;
//   tls::stream<boost::asio::ip::tcp::socket> s(ioc);
//   s.set_verify_callback(tls::host_name_verification("example.com"));
//
//   if constexpr (tls::backend == boost::asio::tls::backend_id::mbedtls) { ... }
//   // or,
//   if (tls::is_mbedtls()) { ... }
//
// As a struct, tls_mbedtls can be passed directly as a template argument:
//
//   template <typename Ns>
//   void setup(typename Ns::context& ctx);
//
//   setup<boost::asio::tls_mbedtls>(ctx);
//

#ifndef BOOST_ASIO_TLS_MBEDTLS_HPP
#define BOOST_ASIO_TLS_MBEDTLS_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include "boost/asio/tls/backend/mbedtls.hpp"
#include "boost/asio/tls/stream.hpp"
#include "boost/asio/tls/host_name_verification.hpp"
#include "boost/asio/tls/error.hpp"

namespace boost {
namespace asio {

/// Tag struct bundle for the mbedTLS backend.
/// Use a type alias to write backend-portable code:
///   using tls = boost::asio::tls_mbedtls;
struct tls_mbedtls {

  using context              = tls::backend::mbedtls_backend::context_type;
  using verify_context       = tls::backend::mbedtls_backend::verify_context;
  using rfc2818_verification = tls::backend::mbedtls_backend::rfc2818_verification;
  using host_name_verification = tls::host_name_verification<tls::backend::mbedtls_backend>;
  using ca_cert_loader         = tls::backend::mbedtls_backend::ca_cert_loader;

  // mbedTLS-specific enums re-exported for convenience.
  using endpoint_type = tls::endpoint_type;

  template<typename Stream>
  using stream = tls::stream<Stream, tls::backend::mbedtls_backend>;

  /// The underlying backend trait struct — use with std::is_same<> for
  /// compile-time backend discrimination.
  using backend_type = tls::backend::mbedtls_backend;

  /// Compile-time backend identifier — use with if constexpr for readable
  /// backend-specific branches without pulling in backend headers directly.
  static constexpr tls::backend_id backend = tls::backend_id::mbedtls;

  // Convenient functions to tell which backend being used.

  inline static constexpr bool is_mbedtls() {
      return true;
  }

  inline static constexpr bool is_boringssl() {
      return false;
  }
};

} // namespace asio
} // namespace boost

#endif // BOOST_ASIO_TLS_MBEDTLS_HPP
