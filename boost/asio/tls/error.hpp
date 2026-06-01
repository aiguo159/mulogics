//
// tls/error.hpp
// ~~~~~~~~~~~~~
//
// Unified TLS Wrapper for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_ERROR_HPP
#define BOOST_ASIO_TLS_ERROR_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>
#include <boost/system/error_code.hpp>

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace error {

enum stream_errors
{
  stream_truncated = 1,
  null_tls_ctxt = 2,
  unspecified_engine_error = 3
};

extern BOOST_ASIO_DECL
const boost::system::error_category& get_stream_category();

static const boost::system::error_category&
  stream_category BOOST_ASIO_UNUSED_VARIABLE
  = boost::asio::tls::error::get_stream_category();

} // namespace error
} // namespace tls
} // namespace asio
} // namespace boost

namespace boost {
namespace system {

template<> struct is_error_code_enum<boost::asio::tls::error::stream_errors>
{
  static const bool value = true;
};

} // namespace system
} // namespace boost

namespace boost {
namespace asio {
namespace tls {
namespace error {

[[nodiscard]] inline boost::system::error_code make_error_code(stream_errors e)
{
  return boost::system::error_code(
      static_cast<int>(e), get_stream_category());
}

} // namespace error
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#include "boost/asio/tls/impl/error.ipp"

#endif // BOOST_ASIO_TLS_ERROR_HPP
