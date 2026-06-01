//
// tls/detail/handshake_op.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~
//
// Adapted from ssl/detail/handshake_op.hpp for mbedTLS.
//
// Copyright (c) 2003-2018 Christopher M. Kohlhoff (chris at kohlhoff dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef BOOST_ASIO_TLS_DETAIL_HANDSHAKE_OP_HPP
#define BOOST_ASIO_TLS_DETAIL_HANDSHAKE_OP_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>
#include "boost/asio/tls/handshake_type.hpp"

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace detail {

class handshake_op
{
public:
  handshake_op(handshake_type type)
    : type_(type)
  {
  }

  static constexpr const char* tracking_name()
  {
    return "tls::stream<>::async_handshake";
  }

  template <typename Engine>
  typename Engine::want operator()(Engine& eng,
      boost::system::error_code& ec,
      std::size_t& bytes_transferred) const
  {
    bytes_transferred = 0;
    return eng.handshake(type_, ec); // Unify client/server direction
  }

  void complete_sync(boost::system::error_code&) const
  {
  }

  template <typename Handler>
  void call_handler(Handler& handler,
      const boost::system::error_code& ec,
      const std::size_t&) const
  {
    static_cast<Handler&&>(handler)(ec);
  }
private:
  handshake_type type_;
};

} // namespace detail
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_DETAIL_HANDSHAKE_OP_HPP
