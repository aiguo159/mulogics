//
// tls/backend/boringssl/ca_cert_loader.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//
// Loads system or file-based CA certificates into a BoringSSL context.
//

#ifndef BOOST_ASIO_TLS_BACKEND_BORINGSSL_CA_CERT_LOADER_HPP
#define BOOST_ASIO_TLS_BACKEND_BORINGSSL_CA_CERT_LOADER_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif

#include <string>

#include <boost/system/error_code.hpp>
#include <boost/system/errc.hpp>

#include "boost/asio/tls/backend/boringssl/context.hpp"
#include "boost/asio/tls/backend/boringssl/error.hpp"

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace boringssl {

/// Loads CA certificates into a BoringSSL context from the OS trust store
/// or from explicit file/directory paths.
///
/// All methods return the number of certificate authorities successfully
/// loaded (≥ 1) on success, or -1 on error (with @p ec set).
///
/// Usage:
///   using tls = boost::asio::tls_boringssl;
///   tls::context ctx(tls::context::tls_client);
///   boost::system::error_code ec;
///   tls::ca_cert_loader::load_system(ctx, ec);
class ca_cert_loader
{
public:
  using context_type = context;

  // ---------------------------------------------------------------------------
  // load_system: load the OS default trust anchors.
  //
  // On Linux: SSL_CTX_set_default_verify_paths() honours SSL_CERT_FILE /
  // SSL_CERT_DIR env vars and the compiled-in defaults.
  // On Android: loads /system/etc/security/cacerts/ directory.
  // Windows / Apple: platform-specific bridging not yet implemented.
  // ---------------------------------------------------------------------------
  static int load_system(context_type& ctx, boost::system::error_code& ec)
  {
#if defined(__ANDROID__)
    return load_dir(ctx, "/system/etc/security/cacerts", ec);

#elif defined(__linux__)
    ctx.set_default_verify_paths(ec);
    return ec ? -1 : 1;

#elif defined(__APPLE__)
    // macOS / iOS: SSL_CTX_set_default_verify_paths() does not reach the
    // Keychain.  Callers must bridge SecTrustCopyAnchorCertificates and feed
    // DER bytes via context::add_certificate_authority().
    ec = boost::system::errc::make_error_code(
        boost::system::errc::not_supported);
    return -1;

#elif defined(_WIN32)
    // Windows: CertOpenSystemStore("ROOT") bridging not yet implemented.
    ec = boost::system::errc::make_error_code(
        boost::system::errc::not_supported);
    return -1;

#else
    ec = boost::system::errc::make_error_code(
        boost::system::errc::not_supported);
    return -1;
#endif
  }

  // ---------------------------------------------------------------------------
  // load_file: load a PEM bundle file (may contain multiple certificates).
  //
  // Uses SSL_CTX_load_verify_locations which handles multi-cert PEM files
  // natively, unlike context::add_certificate_authority which reads only one.
  // ---------------------------------------------------------------------------
  static int load_file(context_type& ctx, const std::string& path,
                       boost::system::error_code& ec)
  {
    return load_locations(ctx, path.c_str(), nullptr, ec);
  }

  // ---------------------------------------------------------------------------
  // load_dir: load all PEM certificate files from a directory.
  //
  // Files must be named by their hash (e.g. as produced by c_rehash).
  // ---------------------------------------------------------------------------
  static int load_dir(context_type& ctx, const std::string& path,
                      boost::system::error_code& ec)
  {
    return load_locations(ctx, nullptr, path.c_str(), ec);
  }

private:
  static int load_locations(context_type& ctx,
                            const char* cafile, const char* cadir,
                            boost::system::error_code& ec)
  {
    if (::SSL_CTX_load_verify_locations(
            ctx.native_handle(), cafile, cadir) != 1) {
      ::ERR_clear_error();
      ec = error::unspecified_engine_error;
      return -1;
    }
    ec = {};
    return 1;
  }
};

} // namespace boringssl
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_BACKEND_BORINGSSL_CA_CERT_LOADER_HPP
