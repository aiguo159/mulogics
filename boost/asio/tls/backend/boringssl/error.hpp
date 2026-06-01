//
// bsl/error.hpp
// ~~~~~~~~~~~~~
//
// API Compatible BoringSSL wrapper for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_BACKEND_BORINGSSL_ERROR_HPP
#define BOOST_ASIO_TLS_BACKEND_BORINGSSL_ERROR_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>
#include <boost/system/error_code.hpp>

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace error {

enum bsl_errors
{
};

extern BOOST_ASIO_DECL
const boost::system::error_category& get_bsl_category();

static const boost::system::error_category&
bsl_category BOOST_ASIO_UNUSED_VARIABLE
  = boost::asio::error::get_bsl_category();

} // namespace error
namespace tls {
namespace backend {
namespace boringssl {
namespace error {

enum stream_errors
{
  /// The underlying stream closed before the ssl stream gracefully shut down.
  stream_truncated = 1,

  /// The underlying SSL context is unspecified.
  unspecified_engine_error,

  /// The TLS context is null.
  null_tls_ctxt
};

extern BOOST_ASIO_DECL
const boost::system::error_category& get_stream_category();

static const boost::system::error_category&
stream_category BOOST_ASIO_UNUSED_VARIABLE
  = boost::asio::tls::backend::boringssl::error::get_stream_category();

} // namespace error
} // namespace boringssl
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

namespace boost {
namespace system {

template<> struct is_error_code_enum<boost::asio::error::bsl_errors>
{
  static const bool value = true;
};

template<> struct is_error_code_enum<boost::asio::tls::backend::boringssl::error::stream_errors>
{
  static const bool value = true;
};

} // namespace system
} // namespace boost

namespace boost {
namespace asio {
namespace error {

[[nodiscard]] inline boost::system::error_code make_error_code(bsl_errors e)
{
  return boost::system::error_code(
      static_cast<int>(e), get_bsl_category());
}

} // namespace error
namespace tls {
namespace backend {
namespace boringssl {
namespace error {

[[nodiscard]] inline boost::system::error_code make_error_code(stream_errors e)
{
  return boost::system::error_code(
      static_cast<int>(e), get_stream_category());
}

} // namespace error

namespace detail {
  void map_native_error(boost::system::error_code& ec);
} // namespace detail

} // namespace boringssl
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#include "boost/asio/tls/backend/boringssl/error.ipp"

#endif // BOOST_ASIO_TLS_BACKEND_BORINGSSL_ERROR_HPP
