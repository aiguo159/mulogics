//
// tls/backend_id.hpp
// ~~~~~~~~~~~~~~~~~~
//
// Unified TLS Wrapper for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_BACKEND_ID_HPP
#define BOOST_ASIO_TLS_BACKEND_ID_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

namespace boost {
namespace asio {
namespace tls {

/// Identifies the TLS backend in use.
/// Available as a constexpr in each backend trait struct and in each
/// tls_mbedtls / tls_boringssl namespace bundle, enabling compile-time
/// dispatch:
///   if constexpr (Tls::backend == tls::backend_id::mbedtls) { ... }
enum class backend_id { mbedtls, boringssl };

} // namespace tls
} // namespace asio
} // namespace boost

#endif // BOOST_ASIO_TLS_BACKEND_ID_HPP
