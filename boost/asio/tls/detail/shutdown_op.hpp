//
// tls/detail/shutdown_op.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~
//
// Adapted from ssl/detail/shutdown_op.hpp for mbedTLS.
//
// Copyright (c) 2003-2018 Christopher M. Kohlhoff (chris at kohlhoff dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef BOOST_ASIO_TLS_DETAIL_SHUTDOWN_OP_HPP
#define BOOST_ASIO_TLS_DETAIL_SHUTDOWN_OP_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>



#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace detail {

class shutdown_op
{
public:
  static constexpr const char* tracking_name()
  {
    return "tls::stream<>::async_shutdown";
  }

  template <typename Engine>
  typename Engine::want operator()(Engine& eng,
      boost::system::error_code& ec,
      std::size_t& bytes_transferred) const
  {
    bytes_transferred = 0;
    return eng.shutdown(ec);
  }

  void complete_sync(boost::system::error_code& ec) const
  {
    if (ec == boost::asio::error::eof)
    {
      ec = boost::system::error_code();
    }
  }

  template <typename Handler>
  void call_handler(Handler& handler,
      const boost::system::error_code& ec,
      const std::size_t&) const
  {
    if (ec == boost::asio::error::eof)
    {
      static_cast<Handler&&>(handler)(boost::system::error_code());
    }
    else
    {
      static_cast<Handler&&>(handler)(ec);
    }
  }
};

} // namespace detail
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_DETAIL_SHUTDOWN_OP_HPP
