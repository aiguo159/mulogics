/*
 * ca_chk_mbt: connect to a host and print which CA signed its TLS certificate.
 *             mbedTLS backend.
 *
 * Usage:
 *   ca_chk_mbt --host www.cnn.com [--port 443] [--verbose]
 *              [--ca_file bundle.pem | --ca_dir /etc/ssl/certs]
 *
 * (default) loads the OS system trust store and reports TRUSTED / UNTRUSTED.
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

#include "mbedtls/ssl.h"
#include "mbedtls/x509_crt.h"
#include "psa/crypto.h"

#include "ca_chk_common.hpp"

// ---------------------------------------------------------------------------

using ns = boost::asio::tls_mbedtls;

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

static void run(ns::context& conf,
                const std::string& host, const std::string& port,
                bool verbose, bool ca_loaded)
{
  boost::asio::io_context ioc;
  boost::asio::ip::tcp::resolver resolver{ioc};
  ns::stream<boost::asio::ip::tcp::socket> stream(ioc);

  boost::system::error_code ec;
  stream.setup(&conf, host.c_str(), ec);
  if (ec) { std::cerr << "setup: " << ec.message() << "\n"; return; }

  // When no CAs loaded, install a verify callback that clears all failure
  // flags so the handshake always succeeds and we can still inspect the chain.
  if (!ca_loaded) {
    stream.set_verify_callback(
        [](bool, ns::verify_context& ctx) { ctx.set_flags(0); return true; });
  }

  auto results = resolver.resolve(host, port, ec);
  if (ec) {
    std::cerr << "resolve " << host << ":" << port << " — " << ec.message() << "\n";
    return;
  }

  stream.connect(results.begin(), results.end(), ec);
  if (ec) { std::cerr << "connect: " << ec.message() << "\n"; return; }

  std::cout << "Host   : " << host << ":" << port << "  [mbedTLS]\n"
            << "Chain  :\n";

  auto* ssl = stream.get_native_handle();
  const mbedtls_x509_crt* crt = mbedtls_ssl_get_peer_cert(ssl);
  if (!crt) { std::cout << "  (no peer certificate)\n"; return; }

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

// ---------------------------------------------------------------------------

int main(int argc, char* argv[])
{
  absl::SetProgramUsageMessage(
      "Print which CA signed a host's TLS certificate (mbedTLS backend).\n"
      "  ca_chk_mbt --host www.cnn.com [--port 443] [--verbose]\n"
      "             [--ca_file bundle.pem | --ca_dir /etc/ssl/certs]");
  absl::ParseCommandLine(argc, argv);

  const std::string host    = absl::GetFlag(FLAGS_host);
  const std::string port    = absl::GetFlag(FLAGS_port);
  const bool        verbose = absl::GetFlag(FLAGS_verbose);
  const std::string ca_file = absl::GetFlag(FLAGS_ca_file);
  const std::string ca_dir  = absl::GetFlag(FLAGS_ca_dir);

  if (host.empty()) { std::cerr << "Error: --host is required.\n"; return 1; }
  if (!ca_file.empty() && !ca_dir.empty()) {
    std::cerr << "Error: --ca_file and --ca_dir are mutually exclusive.\n";
    return 1;
  }

  if (psa_crypto_init() != PSA_SUCCESS) {
    std::cerr << "psa_crypto_init() failed\n";
    return 1;
  }

  ns::context conf;
  if (!conf.setup(ns::endpoint_type::tls_client,
                  ns::context::verify_optional, 5000, "ca_chk_mbt")) {
    std::cerr << "mbedTLS context setup failed\n";
    return 1;
  }

  bool ca_loaded = load_ca<ns>(conf, ca_file, ca_dir);
  run(conf, host, port, verbose, ca_loaded);
  return 0;
}
