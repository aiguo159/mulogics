//
// bsl/impl/error.ipp
// ~~~~~~~~~~~~~~~~~~
//
// API Compatible BoringSSL wrapper for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_BACKEND_BORINGSSL_IMPL_ERROR_IPP
#define BOOST_ASIO_TLS_BACKEND_BORINGSSL_IMPL_ERROR_IPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>
#include "boost/asio/tls/backend/boringssl/error.hpp"
#include <openssl/err.h>

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace error {
namespace detail {

class bsl_category : public boost::system::error_category
{
public:
  const char* name() const BOOST_ASIO_ERROR_CATEGORY_NOEXCEPT
  {
    return "asio.bsl";
  }

  std::string message(int value) const
  {
    char buf[256];
    ERR_error_string_n(value, buf, sizeof(buf));
    return buf;
  }
};

} // namespace detail

inline const boost::system::error_category& get_bsl_category()
{
  static const detail::bsl_category instance;
  return instance;
}

} // namespace error
namespace tls {
namespace backend {
namespace boringssl {
namespace error {
namespace detail {

class stream_category : public boost::system::error_category
{
public:
  const char* name() const BOOST_ASIO_ERROR_CATEGORY_NOEXCEPT
  {
    return "asio.bsl.stream";
  }

  std::string message(int value) const
  {
    switch (value)
    {
    case stream_truncated:
      return "stream truncated";
    case unspecified_engine_error:
      return "unspecified bsl engine error";
    case null_tls_ctxt:
      return "null bsl context";
    default:
      return "asio.bsl.stream error";
    }
  }
};

} // namespace detail

inline const boost::system::error_category& get_stream_category()
{
  static const detail::stream_category instance;
  return instance;
}

} // namespace error

namespace detail {

// Helper to pull the last BoringSSL error thread queue item into system form.
inline void map_native_error(boost::system::error_code& ec)
{
  unsigned long err = 0;
  unsigned long e;
  // Drain the error queue, keeping the *first* reported error code
  // as the most specific failure reason.
  while ((e = ::ERR_get_error()) != 0)
  {
    if (err == 0)
      err = e;
  }

  if (err != 0)
    ec = boost::system::error_code(err, boost::asio::error::get_bsl_category());
  else
    ec = boost::asio::tls::backend::boringssl::error::unspecified_engine_error;
}

} // namespace detail
} // namespace boringssl
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_BACKEND_BORINGSSL_IMPL_ERROR_IPP
