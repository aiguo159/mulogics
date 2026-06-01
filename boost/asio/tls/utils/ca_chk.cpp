/*
 * ca_chk: connect to a host and print which CA signed its TLS certificate.
 *
 * Usage:
 *   ca_chk --host www.cnn.com [--port 443] [--backend mbt|bsl] [--verbose]
 *          [--ca_file /path/to/bundle.pem | --ca_dir /path/to/certs/]
 *
 * CA trust store (mutually exclusive, in order of precedence):
 *   --ca_file  load a specific PEM bundle file
 *   --ca_dir   load all certs from a directory
 *   (default)  load the OS system trust store
 *
 * When CAs are loaded successfully (mbedTLS backend), the tool also reports
 * whether the server certificate is trusted by that store.
 */

#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>

#include <boost/asio/connect.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>

#include "absl/flags/flag.h"
#include "absl/flags/parse.h"
#include "absl/flags/usage.h"

#include "boost/asio/tls_mbedtls.hpp"
#include "boost/asio/tls_boringssl.hpp"

// mbedTLS cert introspection — used in the mbedtls if constexpr branch.
#include "mbedtls/ssl.h"
#include "mbedtls/x509_crt.h"
#include "psa/crypto.h"

// BoringSSL cert introspection — used in the boringssl if constexpr branch.
#include "openssl/ssl.h"
#include "openssl/x509.h"
#include "openssl/bio.h"

// ---------------------------------------------------------------------------

ABSL_FLAG(std::string, host, "",    "Hostname to inspect (required)");
ABSL_FLAG(std::string, port, "443", "Port (default: 443)");
ABSL_FLAG(std::string, backend, "mbt",
          "TLS backend: mbt (mbedTLS) or bsl (BoringSSL)");
ABSL_FLAG(bool, verbose, false,
          "Print full details for each cert in the chain");
ABSL_FLAG(std::string, ca_file, "",
          "PEM bundle file to use as trust store (overrides system default)");
ABSL_FLAG(std::string, ca_dir, "",
          "Directory of PEM cert files to use as trust store"
          " (overrides system default)");

// ---------------------------------------------------------------------------
// mbedTLS helpers
// ---------------------------------------------------------------------------

static std::string mbt_dn(const mbedtls_x509_name* dn)
{
  char buf[512];
  int n = mbedtls_x509_dn_gets(buf, sizeof(buf), dn);
  return n > 0 ? std::string(buf, static_cast<std::size_t>(n)) : "<error>";
}

static void mbt_print_cert(const mbedtls_x509_crt* crt, int depth, bool verbose)
{
  const char* label = depth == 0 ? "Leaf" : "CA  ";
  std::cout << "  [" << depth << "] " << label
            << "  subject : " << mbt_dn(&crt->subject) << "\n"
            << "       issuer  : " << mbt_dn(&crt->issuer) << "\n";
  if (verbose) {
    char info[4096];
    mbedtls_x509_crt_info(info, sizeof(info) - 1, "       ", crt);
    std::cout << info << "\n";
  }
}

// ---------------------------------------------------------------------------
// BoringSSL helpers
// ---------------------------------------------------------------------------

static std::string bsl_dn(X509_NAME* name)
{
  if (!name) return "<null>";
  char* s = X509_NAME_oneline(name, nullptr, 0);
  std::string result = s ? s : "<error>";
  OPENSSL_free(s);
  return result;
}

static void bsl_print_cert(X509* crt, int depth, bool verbose)
{
  const char* label = depth == 0 ? "Leaf" : "CA  ";
  std::cout << "  [" << depth << "] " << label
            << "  subject : " << bsl_dn(X509_get_subject_name(crt)) << "\n"
            << "       issuer  : " << bsl_dn(X509_get_issuer_name(crt)) << "\n";
  if (verbose) {
    BIO* bio = BIO_new(BIO_s_mem());
    if (bio) {
      X509_print(bio, crt);
      char* p = nullptr;
      long n = BIO_get_mem_data(bio, &p);
      std::cout.write(p, n);
      BIO_free(bio);
    }
    std::cout << "\n";
  }
}

// ---------------------------------------------------------------------------
// Common session runner
// ---------------------------------------------------------------------------

namespace tls = boost::asio::tls;

template <typename Backend>
void run(typename Backend::context_type& conf,
         const std::string& host, const std::string& port,
         bool verbose, bool ca_loaded)
{
  boost::asio::io_context ioc;
  boost::asio::ip::tcp::resolver resolver{ioc};
  tls::stream<boost::asio::ip::tcp::socket, Backend> stream(ioc);

  boost::system::error_code ec;
  stream.setup(&conf, host.c_str(), ec);
  if (ec) {
    std::cerr << "setup: " << ec.message() << "\n";
    return;
  }

  // mbedTLS: when no CAs are available, install a verify callback that clears
  // all failure flags so the handshake always succeeds and we can still
  // inspect the cert chain. When CAs are loaded, let real verification run.
  if constexpr (Backend::backend == tls::backend_id::mbedtls) {
    if (!ca_loaded) {
      stream.set_verify_callback(
          [](bool, typename Backend::verify_context& ctx) {
            ctx.set_flags(0);
            return true;
          });
    }
  }

  auto results = resolver.resolve(host, port, ec);
  if (ec) {
    std::cerr << "resolve " << host << ":" << port
              << " — " << ec.message() << "\n";
    return;
  }

  stream.connect(results.begin(), results.end(), ec);
  if (ec) {
    std::cerr << "connect: " << ec.message() << "\n";
    return;
  }

  std::cout << "Host   : " << host << ":" << port
            << "  [" << Backend::name << "]\n"
            << "Chain  :\n";

  // ---- mbedTLS cert chain ------------------------------------------------
  if constexpr (Backend::backend == tls::backend_id::mbedtls) {
    auto* ssl = stream.get_native_handle();
    const mbedtls_x509_crt* crt = mbedtls_ssl_get_peer_cert(ssl);
    if (!crt) {
      std::cout << "  (no peer certificate)\n";
      return;
    }

    int depth = 0;
    for (const mbedtls_x509_crt* it = crt; it; it = it->next)
      mbt_print_cert(it, depth++, verbose);

    const mbedtls_x509_crt* last = crt;
    while (last->next) last = last->next;

    char sub[512], iss[512];
    mbedtls_x509_dn_gets(sub, sizeof(sub), &last->subject);
    mbedtls_x509_dn_gets(iss, sizeof(iss), &last->issuer);

    std::cout << "\nSigned by (direct CA) : " << mbt_dn(&crt->issuer) << "\n";
    if (std::strcmp(sub, iss) == 0)
      std::cout << "Root CA               : " << sub << "\n";
    else
      std::cout << "Root CA (not in chain): " << iss << "\n";

    if (ca_loaded) {
      uint32_t flags = mbedtls_ssl_get_verify_result(ssl);
      if (flags == 0) {
        std::cout << "Verification          : TRUSTED\n";
      } else {
        char vrfy[512];
        mbedtls_x509_crt_verify_info(vrfy, sizeof(vrfy), "  ", flags);
        std::cout << "Verification          : UNTRUSTED\n" << vrfy;
      }
    }
  }

  // ---- BoringSSL cert chain ----------------------------------------------
  if constexpr (Backend::backend == tls::backend_id::boringssl) {
    SSL* ssl = stream.get_native_handle();

    // SSL_get_peer_cert_chain returns the chain starting with the leaf.
    STACK_OF(X509)* chain = SSL_get_peer_cert_chain(ssl);
    int depth = chain ? static_cast<int>(sk_X509_num(chain)) : 0;
    if (depth == 0) {
      std::cout << "  (no certificate chain)\n";
      return;
    }

    for (int i = 0; i < depth; ++i)
      bsl_print_cert(sk_X509_value(chain, i), i, verbose);

    X509* leaf = sk_X509_value(chain, 0);
    X509* last = sk_X509_value(chain, depth - 1);
    bool self_signed = (X509_NAME_cmp(
        X509_get_subject_name(last), X509_get_issuer_name(last)) == 0);

    std::cout << "\nSigned by (direct CA) : "
              << bsl_dn(X509_get_issuer_name(leaf)) << "\n";
    if (self_signed)
      std::cout << "Root CA               : "
                << bsl_dn(X509_get_subject_name(last)) << "\n";
    else
      std::cout << "Root CA (not in chain): "
                << bsl_dn(X509_get_issuer_name(last)) << "\n";
  }
}

// ---------------------------------------------------------------------------

// Load CAs into ctx using the appropriate ca_cert_loader method.
// Returns true and prints a status line on success; prints a warning on failure.
// Ns must be a bundle struct (tls_mbedtls or tls_boringssl).
template <typename Ns>
bool load_ca(typename Ns::context& ctx,
             const std::string& ca_file, const std::string& ca_dir)
{
  boost::system::error_code ec;
  int n = 0;
  std::string source;

  if (!ca_file.empty()) {
    n = Ns::ca_cert_loader::load_file(ctx, ca_file, ec);
    source = "file: " + ca_file;
  } else if (!ca_dir.empty()) {
    n = Ns::ca_cert_loader::load_dir(ctx, ca_dir, ec);
    source = "dir: " + ca_dir;
  } else {
    n = Ns::ca_cert_loader::load_system(ctx, ec);
    source = "system";
  }

  if (n > 0) {
    std::cout << "CA store  : loaded (" << source << ")\n";
    return true;
  }
  std::cerr << "Warning: CA load failed (" << source << "): "
            << ec.message() << " — verification disabled\n";
  return false;
}

// ---------------------------------------------------------------------------

int main(int argc, char* argv[])
{
  absl::SetProgramUsageMessage(
      "Print which CA signed a host's TLS certificate.\n"
      "  ca_chk --host www.cnn.com [--port 443] [--backend mbt|bsl]\n"
      "         [--ca_file bundle.pem | --ca_dir /etc/ssl/certs]\n"
      "         [--verbose]");
  absl::ParseCommandLine(argc, argv);

  const std::string host    = absl::GetFlag(FLAGS_host);
  const std::string port    = absl::GetFlag(FLAGS_port);
  const std::string backend = absl::GetFlag(FLAGS_backend);
  const bool verbose        = absl::GetFlag(FLAGS_verbose);
  const std::string ca_file = absl::GetFlag(FLAGS_ca_file);
  const std::string ca_dir  = absl::GetFlag(FLAGS_ca_dir);

  if (host.empty()) {
    std::cerr << "Error: --host is required.\n";
    return 1;
  }
  if (!ca_file.empty() && !ca_dir.empty()) {
    std::cerr << "Error: --ca_file and --ca_dir are mutually exclusive.\n";
    return 1;
  }

  if (backend == "mbt") {
    if (psa_crypto_init() != PSA_SUCCESS) {
      std::cerr << "psa_crypto_init() failed\n";
      return 1;
    }
    using ns = boost::asio::tls_mbedtls;
    ns::context conf;
    if (!conf.setup(ns::endpoint_type::tls_client,
                    ns::context::verify_optional, 5000, "ca_chk")) {
      std::cerr << "mbedTLS context setup failed\n";
      return 1;
    }
    bool ca_loaded = load_ca<ns>(conf, ca_file, ca_dir);
    run<boost::asio::tls::backend::mbedtls_backend>(
        conf, host, port, verbose, ca_loaded);

  } else if (backend == "bsl") {
    using ns = boost::asio::tls_boringssl;
    ns::context conf(ns::context::tls_client);
    boost::system::error_code ec;
    // verify_none: handshake always succeeds so we can inspect any cert chain.
    conf.set_verify_mode(ns::context::verify_none, ec);
    load_ca<ns>(conf, ca_file, ca_dir);  // informational; verification not used
    run<boost::asio::tls::backend::boringssl_backend>(
        conf, host, port, verbose, /*ca_loaded=*/false);

  } else {
    std::cerr << "Unknown backend '" << backend
              << "'. Use --backend mbt or --backend bsl.\n";
    return 1;
  }

  return 0;
}
