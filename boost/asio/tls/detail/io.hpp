//
// tls/detail/io.hpp
// ~~~~~~~~~~~~~~~~~
//
// Adapted from ssl/detail/io.hpp for mbedTLS.
//
// Copyright (c) 2003-2018 Christopher M. Kohlhoff (chris at kohlhoff dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef BOOST_ASIO_TLS_DETAIL_IO_HPP
#define BOOST_ASIO_TLS_DETAIL_IO_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>

#include <boost/asio/detail/base_from_cancellation_state.hpp>
#include <boost/asio/detail/handler_tracking.hpp>
#include <boost/asio/write.hpp>


#include "boost/asio/tls/detail/stream_core.hpp"

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace detail {

// Synchronous I/O loop.
template <typename Stream, typename Backend, typename Operation>
std::size_t io(Stream& next_layer, stream_core<Backend>& core,
    const Operation& op, boost::system::error_code& ec)
{
  boost::system::error_code io_ec;
  std::size_t bytes_transferred = 0;
  
  using engine_type = typename stream_core<Backend>::engine_type;
  
  do switch (op(core.engine_, ec, bytes_transferred))
  {
  case engine_type::want_input_and_retry:

    // If the engine has no input data, we read some from the transport.
    if (core.engine_.get_input_size() == 0)
    {
      std::size_t bytes_read = next_layer.read_some(
          core.engine_.prepare_input(), io_ec);
      core.engine_.commit_input(bytes_read);
      if (!ec)
      {
        if (io_ec == boost::asio::error::eof && bytes_read > 0)
          ec = boost::system::error_code();
        else
          ec = io_ec;
      }
    }

    // Try the operation again.
    continue;

  case engine_type::want_output_and_retry:

    {
      std::size_t bytes_written = boost::asio::write(next_layer,
          core.engine_.get_output(), io_ec);
      core.engine_.consume_output(bytes_written);
      if (!ec)
        ec = io_ec;
    }

    // Try the operation again.
    continue;

  case engine_type::want_output:

    {
      std::size_t bytes_written = boost::asio::write(next_layer,
          core.engine_.get_output(), io_ec);
      core.engine_.consume_output(bytes_written);
      if (!ec)
        ec = io_ec;
    }

    // Operation is complete. Return result to caller.
    core.engine_.map_error_code(ec);
    op.complete_sync(ec);
    return bytes_transferred;

  default:

    // Operation is complete. Return result to caller.
    core.engine_.map_error_code(ec);
    op.complete_sync(ec);
    return bytes_transferred;

  } while (!ec);

  // Operation failed. Return result to caller.
  core.engine_.map_error_code(ec);
  op.complete_sync(ec);
  return 0;
}

// Asynchronous I/O state machine.
template <typename Stream, typename Backend, typename Operation, typename Handler>
class io_op
  : public boost::asio::detail::base_from_cancellation_state<Handler>
{
public:
  using engine_type = typename stream_core<Backend>::engine_type;

  io_op(Stream& next_layer, stream_core<Backend>& core,
      const Operation& op, Handler& handler)
    : boost::asio::detail::base_from_cancellation_state<Handler>(handler),
      next_layer_(next_layer),
      core_(core),
      op_(op),
      start_(0),
      want_(engine_type::want_nothing),
      bytes_transferred_(0),
      handler_(static_cast<Handler&&>(handler))
  {
  }

  io_op(const io_op& other)
    : boost::asio::detail::base_from_cancellation_state<Handler>(other),
      next_layer_(other.next_layer_),
      core_(other.core_),
      op_(other.op_),
      start_(other.start_),
      want_(other.want_),
      ec_(other.ec_),
      bytes_transferred_(other.bytes_transferred_),
      handler_(other.handler_)
  {
  }

  io_op(io_op&& other)
    : boost::asio::detail::base_from_cancellation_state<Handler>(
        static_cast<
          boost::asio::detail::base_from_cancellation_state<Handler>&&>(other)),
      next_layer_(other.next_layer_),
      core_(other.core_),
      op_(static_cast<Operation&&>(other.op_)),
      start_(other.start_),
      want_(other.want_),
      ec_(other.ec_),
      bytes_transferred_(other.bytes_transferred_),
      handler_(static_cast<Handler&&>(other.handler_))
  {
  }

  void operator()(boost::system::error_code ec,
      std::size_t bytes_transferred = ~std::size_t(0), int start = 0)
  {
    switch (start_ = start)
    {
    case 1: // Called after at least one async operation.
      do
      {
        switch (want_ = op_(core_.engine_, ec_, bytes_transferred_))
        {
        case engine_type::want_input_and_retry:

          // The engine wants more data to be read from input. However, we
          // cannot allow more than one read operation at a time on the
          // underlying transport.
          if (core_.expiry(core_.pending_read_) == core_.neg_infin())
          {
            // Prevent other read operations from being started.
            core_.pending_read_.expires_at(core_.pos_infin());

            BOOST_ASIO_HANDLER_LOCATION((
                  __FILE__, __LINE__, Operation::tracking_name()));

            // Start reading some data from the underlying transport.
            next_layer_.async_read_some(
                core_.engine_.prepare_input(),
                static_cast<io_op&&>(*this));
          }
          else
          {
            BOOST_ASIO_HANDLER_LOCATION((
                  __FILE__, __LINE__, Operation::tracking_name()));

            // Wait until the current read operation completes.
            core_.pending_read_.async_wait(static_cast<io_op&&>(*this));
          }

          // Yield control until asynchronous operation completes.
          return;

        case engine_type::want_output_and_retry:
        case engine_type::want_output:

          // The engine wants some data to be written to the output.
          if (core_.expiry(core_.pending_write_) == core_.neg_infin())
          {
            // Prevent other write operations from being started.
            core_.pending_write_.expires_at(core_.pos_infin());

            BOOST_ASIO_HANDLER_LOCATION((
                  __FILE__, __LINE__, Operation::tracking_name()));

            // Start writing all the data to the underlying transport.
            boost::asio::async_write(next_layer_,
                core_.engine_.get_output(),
                static_cast<io_op&&>(*this));
          }
          else
          {
            BOOST_ASIO_HANDLER_LOCATION((
                  __FILE__, __LINE__, Operation::tracking_name()));

            // Wait until the current write operation completes.
            core_.pending_write_.async_wait(static_cast<io_op&&>(*this));
          }

          // Yield control until asynchronous operation completes.
          return;

        default:

          // The TLS operation is done and we can invoke the handler, but we
          // have to keep in mind that this function might be being called from
          // the async operation's initiating function. In this case we're not
          // allowed to call the handler directly. Instead, issue a zero-sized
          // read so the handler runs "as-if" posted using io_context::post().
          if (start)
          {
            BOOST_ASIO_HANDLER_LOCATION((
                  __FILE__, __LINE__, Operation::tracking_name()));

            next_layer_.async_read_some(
                boost::asio::buffer(core_.engine_.prepare_input(), 0),
                static_cast<io_op&&>(*this));

            // Yield control until asynchronous operation completes.
            return;
          }
          else
          {
            // Continue on to run handler directly.
            break;
          }
        }

        default:
        if (bytes_transferred == ~std::size_t(0))
          bytes_transferred = 0; // Timer cancellation, no data transferred.
        else if (!ec_)
        {
          if (ec == boost::asio::error::eof && bytes_transferred > 0)
            ec_ = boost::system::error_code();
          else
            ec_ = ec;
        }

        switch (want_)
        {
        case engine_type::want_input_and_retry:

          // Add received data to the engine's input.
          core_.engine_.commit_input(bytes_transferred);

          // Release any waiting read operations.
          core_.pending_read_.expires_at(core_.neg_infin());

          // Check for cancellation before continuing.
          if (this->cancelled() != cancellation_type::none)
          {
            ec_ = boost::asio::error::operation_aborted;
            break;
          }

          // Try the operation again.
          continue;

        case engine_type::want_output_and_retry:

          // Consume bytes transferred to the transport layer.
          core_.engine_.consume_output(bytes_transferred);

          // Release any waiting write operations.
          core_.pending_write_.expires_at(core_.neg_infin());

          // Check for cancellation before continuing.
          if (this->cancelled() != cancellation_type::none)
          {
            ec_ = boost::asio::error::operation_aborted;
            break;
          }

          // Try the operation again.
          continue;

        case engine_type::want_output:

          // Consume bytes transferred to the transport layer.
          core_.engine_.consume_output(bytes_transferred);

          // Release any waiting write operations.
          core_.pending_write_.expires_at(core_.neg_infin());

          // Fall through to call handler.

        default:

          // Pass the result to the handler.
          op_.call_handler(handler_,
              core_.engine_.map_error_code(ec_),
              ec_ ? 0 : bytes_transferred_);

          // Our work here is done.
          return;
        }
      } while (!ec_);

      // Operation failed. Pass the result to the handler.
      op_.call_handler(handler_, core_.engine_.map_error_code(ec_), 0);
    }
  }

//private:
  Stream& next_layer_;
  stream_core<Backend>& core_;
  Operation op_;
  int start_;
  typename engine_type::want want_;
  boost::system::error_code ec_;
  std::size_t bytes_transferred_;
  Handler handler_;
};

template <typename Stream, typename Backend, typename Operation, typename Handler>
inline bool asio_handler_is_continuation(
    io_op<Stream, Backend, Operation, Handler>* this_handler)
{
  return this_handler->start_ == 0 ? true
    : boost_asio_handler_cont_helpers::is_continuation(this_handler->handler_);
}

template <typename Stream, typename Backend, typename Operation, typename Handler>
inline void async_io(Stream& next_layer, stream_core<Backend>& core,
    const Operation& op, Handler& handler)
{
  io_op<Stream, Backend, Operation, Handler>(
    next_layer, core, op, handler)(
      boost::system::error_code(), 0, 1);
}

} // namespace detail
} // namespace tls

// Associator specialization for io_op, forwarding to the handler.
template <template <typename, typename> class Associator,
    typename Stream, typename Backend, typename Operation,
    typename Handler, typename DefaultCandidate>
struct associator<Associator,
    tls::detail::io_op<Stream, Backend, Operation, Handler>,
    DefaultCandidate>
  : Associator<Handler, DefaultCandidate>
{
  static typename Associator<Handler, DefaultCandidate>::type get(
      const tls::detail::io_op<Stream, Backend, Operation, Handler>& h) noexcept
  {
    return Associator<Handler, DefaultCandidate>::get(h.handler_);
  }

  static auto get(const tls::detail::io_op<Stream, Backend, Operation, Handler>& h,
      const DefaultCandidate& c) noexcept
    -> decltype(Associator<Handler, DefaultCandidate>::get(h.handler_, c))
  {
    return Associator<Handler, DefaultCandidate>::get(h.handler_, c);
  }
};

} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_DETAIL_IO_HPP
