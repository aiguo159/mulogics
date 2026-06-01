//
// tls/backend/mbedtls/ca_cert_loader.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//
// Loads system or file-based CA certificates into an mbedTLS conf_ctxt.
//

#ifndef BOOST_ASIO_TLS_BACKEND_MBEDTLS_CA_CERT_LOADER_HPP
#define BOOST_ASIO_TLS_BACKEND_MBEDTLS_CA_CERT_LOADER_HPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif

#include <string>

#include <boost/system/error_code.hpp>
#include <boost/system/errc.hpp>

#include "boost/asio/tls/backend/mbedtls/conf_ctxt.hpp"

#include <boost/asio/detail/push_options.hpp>

namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace mbedtls {

/// Loads CA certificates into a conf_ctxt from the OS trust store or
/// from explicit file/directory paths.
///
/// All methods return the number of certificates successfully loaded (≥ 1)
/// on success, or -1 on error (with @p ec set).
///
/// Usage:
///   using tls = boost::asio::tls_mbedtls;
///   tls::context ctx;
///   ctx.setup(...);
///   boost::system::error_code ec;
///   tls::ca_cert_loader::load_system(ctx, ec);
class ca_cert_loader
{
public:
  using context_type = conf_ctxt;

  // ---------------------------------------------------------------------------
  // load_system: load the OS default trust anchors.
  // ---------------------------------------------------------------------------
  static int load_system(context_type& ctx, boost::system::error_code& ec)
  {
#if defined(__ANDROID__)
    return load_dir(ctx, "/system/etc/security/cacerts", ec);

#elif defined(__linux__)
    // Try well-known bundle file paths in order; stop at the first that works.
    static const char* const kBundles[] = {
      "/etc/ssl/certs/ca-certificates.crt",  // Debian / Ubuntu / Raspbian
      "/etc/pki/tls/certs/ca-bundle.crt",    // RHEL / Fedora / CentOS
      "/etc/ssl/ca-bundle.pem",              // openSUSE
      "/etc/ssl/cert.pem",                   // Alpine Linux
      nullptr
    };
    for (const char* const* p = kBundles; *p; ++p) {
      boost::system::error_code tmp;
      int n = load_file(ctx, *p, tmp);
      if (n > 0) { ec = {}; return n; }
    }
    ec = boost::system::errc::make_error_code(
        boost::system::errc::no_such_file_or_directory);
    return -1;

#elif defined(__APPLE__)
    // macOS / iOS: no file-based bundle; use SecTrustCopyAnchorCertificates.
    // Not implemented — callers should feed DER bytes via load_file or
    // bridge the Security framework themselves.
    ec = boost::system::errc::make_error_code(
        boost::system::errc::not_supported);
    return -1;

#elif defined(_WIN32)
    // Windows: use CertOpenSystemStore("ROOT") + CertEnumCertificatesInStore.
    // Not implemented — callers should bridge via the Win32 Crypto API.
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
  // load_file: parse a PEM bundle file (may contain multiple certificates).
  // ---------------------------------------------------------------------------
  static int load_file(context_type& ctx, const std::string& path,
                       boost::system::error_code& ec)
  {
    return ctx.add_ca_cert(path.c_str(), ec);
  }

  // ---------------------------------------------------------------------------
  // load_dir: parse a directory of individual PEM certificate files.
  //
  // mbedtls_x509_crt_parse_path returns 0 if all certs parsed, a positive
  // count of failed parses (partial success), or a negative error code.
  // ---------------------------------------------------------------------------
  static int load_dir(context_type& ctx, const std::string& path,
                      boost::system::error_code& ec)
  {
    int ret = mbedtls_x509_crt_parse_path(
        ctx.get_native_ca_chain(), path.c_str());
    if (ret < 0) {
      ec = boost::asio::error::make_error_code(
          static_cast<boost::asio::error::tls_errors>(ret));
      return -1;
    }
    // ret >= 0: success; ret > 0 means that many certs could not be parsed
    // (others loaded fine — treat as success).
    ec = {};
    return 1;
  }
};

} // namespace mbedtls
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_BACKEND_MBEDTLS_CA_CERT_LOADER_HPP
