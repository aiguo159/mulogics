//
// tls/impl/error.ipp
// ~~~~~~~~~~~~~~~~~~
//
// Adopted from ssl/impl/error.ipp with the following copyright:
//
// Copyright (c) 2003-2018 Christopher M. Kohlhoff (chris at kohlhoff dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef BOOST_ASIO_TLS_BACKEND_MBEDTLS_IMPL_ERROR_IPP
#define BOOST_ASIO_TLS_BACKEND_MBEDTLS_IMPL_ERROR_IPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>

#include "boost/asio/tls/backend/mbedtls/error.hpp"
#include "mbedtls/error.h"
#include "mbedtls/net_sockets.h"

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {

namespace detail {

class tls_category : public boost::system::error_category
{
public:
  const char* name() const BOOST_ASIO_ERROR_CATEGORY_NOEXCEPT
  {
    return "asio.tls";
  }

  std::string message(int value) const
  {
    switch (value) {
    case boost::asio::tls::backend::mbedtls::error_code::null_tls_ctxt:
      return "asio.tls: null tls context";
    default: {
      char buf[256];
      mbedtls_strerror(value, buf, sizeof(buf));
      return std::string("asio.tls: ") + buf;
    }
    }
  }
};

inline const tls_category tls_category_instance;

} // namespace detail

namespace error {

inline const boost::system::error_category& get_tls_category()
{
  return detail::tls_category_instance;
}

} // namespace error

namespace tls {
namespace backend {
namespace mbedtls {
namespace error {


// Map native TLS error to boost error.
inline void map_native_error(boost::system::error_code& ec, int ret)
{
  if (ret == MBEDTLS_ERR_NET_INVALID_CONTEXT)
  {
    ec = make_error_code(boost::system::errc::bad_file_descriptor);
  } else if (ret == MBEDTLS_ERR_NET_CONN_RESET) {
    ec = make_error_code(boost::system::errc::broken_pipe);
  } else {
    ec = asio::error::make_error_code((asio::error::tls_errors)ret);
  }
}

} // namespace error
} // namespace mbedtls
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_BACKEND_MBEDTLS_IMPL_ERROR_IPP
