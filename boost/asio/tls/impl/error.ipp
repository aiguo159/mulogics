//
// tls/impl/error.ipp
// ~~~~~~~~~~~~~~~~~~
//
// Unified TLS Wrapper for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_IMPL_ERROR_IPP
#define BOOST_ASIO_TLS_IMPL_ERROR_IPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>

#include "boost/asio/tls/error.hpp"

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace error {

namespace detail {

class stream_category : public boost::system::error_category
{
public:
  const char* name() const BOOST_ASIO_ERROR_CATEGORY_NOEXCEPT
  {
    return "asio.tls.stream";
  }

  std::string message(int value) const
  {
    switch (value)
    {
    case stream_truncated: return "stream truncated";
    case null_tls_ctxt: return "null tls context";
    case unspecified_engine_error: return "unspecified tls engine error";
    default: return "asio.tls.stream error";
    }
  }
};

inline const stream_category stream_category_instance;

} // namespace detail

inline const boost::system::error_category& get_stream_category()
{
  return detail::stream_category_instance;
}

} // namespace error
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_IMPL_ERROR_IPP
