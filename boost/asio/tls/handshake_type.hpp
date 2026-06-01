//
// tls/handshake_type.hpp
// ~~~~~~~~~~~~~~~~~~~~~~
//
// Handshake direction enum for tls::stream.
//

#ifndef BOOST_ASIO_TLS_HANDSHAKE_TYPE_HPP
#define BOOST_ASIO_TLS_HANDSHAKE_TYPE_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {

/// Handshake direction passed to tls::stream::handshake() /
/// tls::stream::async_handshake().
enum class handshake_type
{
  client,  ///< Perform handshaking as a TLS client.
  server   ///< Perform handshaking as a TLS server.
};

} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_HANDSHAKE_TYPE_HPP
