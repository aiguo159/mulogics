//
// tls/rfc2818_verification.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//
// Adopted from ssl/rfc2818_verification.hpp, with the following copyright:
//
// Copyright (c) 2003-2018 Christopher M. Kohlhoff (chris at kohlhoff dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef BOOST_ASIO_TLS_BACKEND_MBEDTLS_RFC2818_VERIFICATION_HPP
#define BOOST_ASIO_TLS_BACKEND_MBEDTLS_RFC2818_VERIFICATION_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>

#include <string>

#include <boost/asio/detail/push_options.hpp>

#include "boost/asio/tls/backend/mbedtls/verify_context.hpp"
#include "mbedtls/x509_crt.h"
#include "mbedtls/oid.h"

namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace mbedtls {

/// Verifies a certificate against a hostname according to the rules described
/// in RFC 2818.
/**
 * @par Example
 * The following example shows how to synchronously open a secure connection to
 * a given host name:
 * @code
 * using boost::asio::ip::tcp;
 * namespace tls = boost::asio::tls;
 * typedef tls::stream<tcp::socket> tls_socket;
 *
 * // Create a context that uses the default paths for finding CA certificates.
 * tls::context ctx(tls::context::tlsv23);
 * ctx.set_default_verify_paths();
 *
 * // Open a socket and connect it to the remote host.
 * boost::asio::io_context io_context;
 * tls_socket sock(io_context, ctx);
 * tcp::resolver resolver(io_context);
 * tcp::resolver::query query("host.name", "https");
 * boost::asio::connect(sock.lowest_layer(), resolver.resolve(query));
 * sock.lowest_layer().set_option(tcp::no_delay(true));
 *
 * // Perform SSL handshake and verify the remote host's certificate.
 * sock.set_verify_mode(tls::verify_peer);
 * sock.set_verify_callback(tls::rfc2818_verification("host.name"));
 * sock.handshake(tls_socket::client);
 *
 * // ... read and write as normal ...
 * @endcode
 */
class rfc2818_verification
{
public:
  /// The type of the function object's result.
  using result_type = bool;

  /// Constructor.
  explicit rfc2818_verification(const std::string& host, bool allow_cn = false)
    : host_(host), allow_cn_(allow_cn)
  {
  }

  /// Perform certificate verification.
  BOOST_ASIO_DECL bool operator()(
      bool preverified, verify_context& ctx) const;

  /*BOOST_ASIO_DECL bool operator()(
      bool preverified, void* ctx) const
  {
    return operator()(preverified, reinterpret_cast<cert_verify_context *>(ctx));
  }*/

protected:
  // Helper function to check a host name against a pattern.
  BOOST_ASIO_DECL static bool match_pattern(const char* pattern,
      std::size_t pattern_length, const char* host);

private:

  // Helper function to check a host name against an IPv4 address
  // The host name to be checked.
  std::string host_;
  // Whether to allow falling back to Common Name matching if Subject Alternative Names
  // are missing. Defaults to false (RFC 6125 compliant).
  bool allow_cn_;
};

} // namespace mbedtls
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#if defined(BOOST_ASIO_HEADER_ONLY)
# include "boost/asio/tls/backend/mbedtls/impl/rfc2818_verification.ipp"
#endif // defined(BOOST_ASIO_HEADER_ONLY)

/*-----------------------------------------------------------------------------
 * Note on `host_name_verification` and legacy Common Name (CN) matching:
 *-----------------------------------------------------------------------------
 *
 * 1. The wrapper `host_name_verification`
 * `rfc2818_verification` acts as the underlying core implementation for
 * `host_name_verification`, which is the modern front-end API alias provided
 * to developers (it stores an `rfc2818_verification` under the hood).
 *
 * 2. Client Application usage
 * `asio/tls` does not internally attach this callback to sockets itself.
 * Because mbedTLS does hostname verification natively as soon as you call
 * `stream.setup(conf, host)`, there's no technical requirement for inserts.
 * It is provided purely so that developers migrating from strictly OpenSSL-based
 * code (`boost::asio::ssl`) can seamlessly switch out namespaces without their
 * legacy code breaking.
 *
 * 3. Forced connection to legacy servers (CN only, no SAN)
 * Enabling `allow_cn_ = true` on the C++ callback object alone will not work
 * if mbedTLS is also natively tracking the hostname, because mbedTLS will
 * eagerly reject the certificate before the callback fires.
 *
 * If a consumer actually wanted to force connecting to a highly legacy server
 * that only has a CN, they would have to do TWO things:
 *
 *   a) Skip passing the hostname entirely during the handshake/setup so mbedTLS
 *      doesn't natively enforce strict SAN resolution:
 *
 *      stream.setup(conf, nullptr, ec); // Tell mbedTLS not to check hostname natively
 *
 *   b) Manually wire up the C++ `host_name_verification` callback and
 *      explicitly enable `allow_cn=true`:
 *
 *      stream.set_verify_callback(
 *          boost::asio::tls::host_name_verification("legacy-server.local", true)
 *      );
 *
 * By doing this, the user completely bypasses mbedTLS's strict native checker,
 * and hands all validation responsibility over to the C++ callback layer, which
 * will permit the CN match since `allow_cn = true`.
 *
 *-----------------------------------------------------------------------------
 */

#endif // BOOST_ASIO_TLS_BACKEND_MBEDTLS_RFC2818_VERIFICATION_HPP
