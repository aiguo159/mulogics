//
// tls/host_name_verification.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//
// Unified TLS Wrapper for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_HOST_NAME_VERIFICATION_HPP
#define BOOST_ASIO_TLS_HOST_NAME_VERIFICATION_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <string>
#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {

/// Hostname-based certificate verifier, parameterised on the TLS backend.
/// Wraps the backend's rfc2818_verification under a stable name so that
/// generic code written against a namespace alias works unchanged:
///
///   using tls = boost::asio::tls_mbedtls; // or tls_boringssl
///   s.set_verify_callback(tls::host_name_verification("example.com"));
///
template<typename Backend>
class host_name_verification
{
public:
  using result_type = bool;

  explicit host_name_verification(const std::string& host, bool allow_cn = false)
    : impl_(host, allow_cn)
  {
  }

  bool operator()(bool preverified, typename Backend::verify_context& ctx) const
  {
    return impl_(preverified, ctx);
  }

private:
  typename Backend::rfc2818_verification impl_;
};

} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_HOST_NAME_VERIFICATION_HPP
