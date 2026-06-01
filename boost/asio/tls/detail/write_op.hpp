//
// tls/detail/write_op.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~
//
// Adapted from ssl/detail/write_op.hpp for mbedTLS.
//
// Copyright (c) 2003-2018 Christopher M. Kohlhoff (chris at kohlhoff dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef BOOST_ASIO_TLS_DETAIL_WRITE_OP_HPP
#define BOOST_ASIO_TLS_DETAIL_WRITE_OP_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>
#include <boost/asio/detail/buffer_sequence_adapter.hpp>



#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace detail {

template <typename ConstBufferSequence>
class write_op
{
public:
  static constexpr const char* tracking_name()
  {
    return "tls::stream<>::async_write_some";
  }

  write_op(const ConstBufferSequence& buffers)
    : buffers_(buffers)
  {
  }

  template <typename Engine>
  typename Engine::want operator()(Engine& eng,
      boost::system::error_code& ec,
      std::size_t& bytes_transferred) const
  {
    constexpr std::size_t storage_size =
      boost::asio::detail::buffer_sequence_adapter<boost::asio::const_buffer,
        ConstBufferSequence>::linearisation_storage_size;

    static_assert(storage_size <= 16384,
        "Buffer sequence linearisation_storage_size is too large for stack allocation");

    unsigned char storage[storage_size == 0 ? 1 : storage_size];

    boost::asio::const_buffer buffer =
      boost::asio::detail::buffer_sequence_adapter<boost::asio::const_buffer,
        ConstBufferSequence>::linearise(buffers_, boost::asio::buffer(storage));

    return eng.write(buffer, ec, bytes_transferred);
  }

  void complete_sync(boost::system::error_code&) const
  {
  }

  template <typename Handler>
  void call_handler(Handler& handler,
      const boost::system::error_code& ec,
      const std::size_t& bytes_transferred) const
  {
    static_cast<Handler&&>(handler)(ec, bytes_transferred);
  }

private:
  ConstBufferSequence buffers_;
};

} // namespace detail
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_DETAIL_WRITE_OP_HPP
