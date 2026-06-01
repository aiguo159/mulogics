//
// tls/verify_context.hpp
// ~~~~~~~~~~~~~~~~~~~~~~
//
// mbedTLS context implementations.
//

#ifndef BOOST_ASIO_TLS_BACKEND_MBEDTLS_VERIFY_CONTEXT_HPP
#define BOOST_ASIO_TLS_BACKEND_MBEDTLS_VERIFY_CONTEXT_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>

#include "mbedtls/x509_crt.h"

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace mbedtls {

class verify_context
{
public:
  using native_handle_type = mbedtls_x509_crt*;

  verify_context(native_handle_type crt, int depth, uint32_t *flags)
    : crt_(crt), depth_(depth), flags_(flags)
  {
  }

  native_handle_type native_handle() const { return crt_; }
  int depth() const { return depth_; }
  uint32_t flags() const { return *flags_; }
  void set_flags(uint32_t f) { *flags_ = f; }

private:
  mbedtls_x509_crt *crt_;
  int depth_;
  uint32_t *flags_;
};

} // namespace mbedtls
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_BACKEND_MBEDTLS_VERIFY_CONTEXT_HPP
