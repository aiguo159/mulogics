//
// tls/error.hpp
// ~~~~~~~~~~~~~
//
// Adopted from ssl/error.hpp with the following copyright:
//
// Copyright (c) 2003-2018 Christopher M. Kohlhoff (chris at kohlhoff dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef BOOST_ASIO_TLS_BACKEND_MBEDTLS_ERROR_HPP
#define BOOST_ASIO_TLS_BACKEND_MBEDTLS_ERROR_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>
#include <boost/system/error_code.hpp>

#include <boost/asio/detail/push_options.hpp>

#include "boost/asio/tls/error.hpp"

namespace boost {
namespace asio {
namespace error {

enum tls_errors
{
  // Error numbers are those produced by mbedtls.
};

extern BOOST_ASIO_DECL
const boost::system::error_category& get_tls_category();

static const boost::system::error_category&
  tls_category BOOST_ASIO_UNUSED_VARIABLE
  = boost::asio::error::get_tls_category();

} // namespace error

namespace tls {
namespace backend {
namespace mbedtls {

// @todo: move error code to a separate file?
enum error_code {
  null_tls_ctxt = -1
};

} // namespace mbedtls
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

namespace boost {
namespace system {

template<> struct is_error_code_enum<boost::asio::error::tls_errors>
{
  static const bool value = true;
};



} // namespace system
} // namespace boost

namespace boost {
namespace asio {
namespace error {

[[nodiscard]] inline boost::system::error_code make_error_code(tls_errors e)
{
  return boost::system::error_code(
      static_cast<int>(e), get_tls_category());
}

} // namespace error

namespace tls {
namespace backend {
namespace mbedtls {
namespace error {

// #include "boost/asio/tls/error.hpp" inside the top using the global wrapper
inline void set_tls_error(boost::system::error_code *ec, int err)
{
  ec->assign(err, boost::asio::error::tls_category);
}

inline void set_stream_error(boost::system::error_code *ec, int err)
{
  ec->assign(err, boost::asio::tls::error::stream_category);
}

} // namespace error
} // namespace mbedtls
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

//#if defined(BOOST_ASIO_HEADER_ONLY)
# include "boost/asio/tls/backend/mbedtls/error.ipp"
//#endif // defined(BOOST_ASIO_HEADER_ONLY)

#endif // BOOST_ASIO_TLS_BACKEND_MBEDTLS_ERROR_HPP
