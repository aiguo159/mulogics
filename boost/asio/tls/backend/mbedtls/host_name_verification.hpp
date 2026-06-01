//
// tls/host_name_verification.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef BOOST_ASIO_TLS_BACKEND_MBEDTLS_HOST_NAME_VERIFICATION_HPP
#define BOOST_ASIO_TLS_BACKEND_MBEDTLS_HOST_NAME_VERIFICATION_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <string>

#include <boost/asio/detail/push_options.hpp>

#include "boost/asio/tls/backend/mbedtls/rfc2818_verification.hpp"

namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace mbedtls {

/// Modern alias for hostname verification (matches boost::asio/ssl convention).
class host_name_verification
{
public:
  using result_type = bool;

  explicit host_name_verification(const std::string& host, bool allow_cn = false)
    : impl_(host, allow_cn)
  {
  }

  bool operator()(bool preverified, cert_verify_context *ctx) const
  {
    return impl_(preverified, ctx);
  }

private:
  rfc2818_verification impl_;
};

} // namespace mbedtls
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_BACKEND_MBEDTLS_HOST_NAME_VERIFICATION_HPP
