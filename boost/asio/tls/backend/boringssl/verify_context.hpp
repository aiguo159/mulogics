//
// bsl/verify_context.hpp
// ~~~~~~~~~~~~~~~~~~~~~~
//
// API Compatible BoringSSL wrapper for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_BACKEND_BORINGSSL_VERIFY_CONTEXT_HPP
#define BOOST_ASIO_TLS_BACKEND_BORINGSSL_VERIFY_CONTEXT_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>

#include <openssl/ssl.h>
#include <openssl/x509.h>

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace boringssl {

/// The verify_context class is used to pass information to a verify callback.
class verify_context
{
public:
  /// The native context type.
  using native_handle_type = X509_STORE_CTX*;

  /// Constructor.
  explicit verify_context(native_handle_type handle)
    : handle_(handle)
  {
  }

  /// Get the underlying implementation in the native type.
  native_handle_type native_handle()
  {
    return handle_;
  }

private:
  native_handle_type handle_;
};

} // namespace boringssl
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_BACKEND_BORINGSSL_VERIFY_CONTEXT_HPP
