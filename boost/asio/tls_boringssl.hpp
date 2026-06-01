//
// asio/tls_boringssl.hpp
// ~~~~~~~~~~~~~~~~~~~~~~
//
// Convenience header: pulls in the BoringSSL backend and exposes a
// self-contained tag struct `boost::asio::tls_boringssl`.
//
// Typical usage:
//
//   #include "boost/asio/tls_boringssl.hpp"
//   using tls = boost::asio::tls_boringssl;
//
//   tls::context  ctx(tls::context::tls_client);
//   tls::stream<boost::asio::ip::tcp::socket> s(ioc);
//   s.set_verify_callback(tls::host_name_verification("example.com"));
//
//   if constexpr (tls::backend == boost::asio::tls::backend_id::boringssl) { ... }
//   // or,
//   if (tls::is_boringssl()) { ... }
//
// As a struct, tls_boringssl can be passed directly as a template argument:
//
//   template <typename Ns>
//   void setup(typename Ns::context& ctx);
//
//   setup<boost::asio::tls_boringssl>(ctx);
//

#ifndef BOOST_ASIO_TLS_BORINGSSL_HPP
#define BOOST_ASIO_TLS_BORINGSSL_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include "boost/asio/tls/backend/boringssl.hpp"
#include "boost/asio/tls/stream.hpp"
#include "boost/asio/tls/host_name_verification.hpp"
#include "boost/asio/tls/error.hpp"

namespace boost {
namespace asio {

/// Tag struct bundle for the BoringSSL backend.
/// Use a type alias to write backend-portable code:
///   using tls = boost::asio::tls_boringssl;
struct tls_boringssl {

  using context              = tls::backend::boringssl_backend::context_type;
  using verify_context       = tls::backend::boringssl_backend::verify_context;
  using rfc2818_verification = tls::backend::boringssl_backend::rfc2818_verification;
  using host_name_verification = tls::host_name_verification<tls::backend::boringssl_backend>;
  using ca_cert_loader         = tls::backend::boringssl_backend::ca_cert_loader;

  template<typename Stream>
  using stream = tls::stream<Stream, tls::backend::boringssl_backend>;

  /// The underlying backend trait struct — use with std::is_same<> for
  /// compile-time backend discrimination.
  using backend_type = tls::backend::boringssl_backend;

  /// Compile-time backend identifier — use with if constexpr for readable
  /// backend-specific branches without pulling in backend headers directly.
  static constexpr tls::backend_id backend = tls::backend_id::boringssl;

  // Convenient functions to tell which backend being used.

  inline static constexpr bool is_mbedtls() {
      return false;
  }

  inline static constexpr bool is_boringssl() {
      return true;
  }
};

} // namespace asio
} // namespace boost

#endif // BOOST_ASIO_TLS_BORINGSSL_HPP
