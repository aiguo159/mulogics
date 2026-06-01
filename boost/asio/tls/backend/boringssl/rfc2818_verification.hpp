//
// bsl/rfc2818_verification.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//
// API Compatible BoringSSL wrapper for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_BACKEND_BORINGSSL_RFC2818_VERIFICATION_HPP
#define BOOST_ASIO_TLS_BACKEND_BORINGSSL_RFC2818_VERIFICATION_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>

#include <string>

#include <boost/asio/detail/push_options.hpp>

#include "boost/asio/tls/backend/boringssl/verify_context.hpp"

namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace boringssl {

/// Verifies a certificate against a hostname according to the rules described
/// in RFC 2818 and RFC 6125.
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

protected:
  // Helper function to check a host name against a pattern.
  BOOST_ASIO_DECL static bool match_pattern(const char* pattern,
      std::size_t pattern_length, const char* host);

private:

  // The host name to be checked.
  std::string host_;
  // Whether to allow falling back to Common Name matching if Subject Alternative Names
  // are missing. Defaults to false (RFC 6125 compliant).
  bool allow_cn_;
};

} // namespace boringssl
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#include "boost/asio/tls/backend/boringssl/impl/rfc2818_verification.ipp"

#endif // BOOST_ASIO_TLS_BACKEND_BORINGSSL_RFC2818_VERIFICATION_HPP
