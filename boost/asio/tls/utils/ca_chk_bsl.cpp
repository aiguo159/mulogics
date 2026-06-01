/*
 * ca_chk_bsl: connect to a host and print which CA signed its TLS certificate.
 *             BoringSSL backend.
 *
 * Usage:
 *   ca_chk_bsl --host www.cnn.com [--port 443] [--verbose]
 *              [--ca_file bundle.pem | --ca_dir /etc/ssl/certs]
 *
 * Note: BoringSSL runs with verify_none so the handshake always succeeds;
 * the CA store is loaded for informational display only.
 */

#include <iostream>
#include <string>

#include <boost/asio/connect.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>

#include "absl/flags/flag.h"
#include "absl/flags/parse.h"
#include "absl/flags/usage.h"

#include "boost/asio/tls_boringssl.hpp"

#include "openssl/bio.h"
#include "openssl/ssl.h"
#include "openssl/x509.h"

#include "ca_chk_common.hpp"

// ---------------------------------------------------------------------------

using ns = boost::asio::tls_boringssl;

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
      long  n = BIO_get_mem_data(bio, &p);
      std::cout.write(p, n);
      BIO_free(bio);
    }
    std::cout << "\n";
  }
}

// ---------------------------------------------------------------------------

static void run(ns::context& conf,
                const std::string& host, const std::string& port,
                bool verbose)
{
  boost::asio::io_context ioc;
  boost::asio::ip::tcp::resolver resolver{ioc};
  ns::stream<boost::asio::ip::tcp::socket> stream(ioc);

  boost::system::error_code ec;
  stream.setup(&conf, host.c_str(), ec);
  if (ec) { std::cerr << "setup: " << ec.message() << "\n"; return; }

  auto results = resolver.resolve(host, port, ec);
  if (ec) {
    std::cerr << "resolve " << host << ":" << port << " — " << ec.message() << "\n";
    return;
  }

  stream.connect(results.begin(), results.end(), ec);
  if (ec) { std::cerr << "connect: " << ec.message() << "\n"; return; }

  std::cout << "Host   : " << host << ":" << port << "  [BoringSSL]\n"
            << "Chain  :\n";

  SSL* ssl = stream.get_native_handle();
  STACK_OF(X509)* chain = SSL_get_peer_cert_chain(ssl);
  int depth = chain ? static_cast<int>(sk_X509_num(chain)) : 0;
  if (depth == 0) { std::cout << "  (no certificate chain)\n"; return; }

  for (int i = 0; i < depth; ++i)
    bsl_print_cert(sk_X509_value(chain, i), i, verbose);

  X509* leaf = sk_X509_value(chain, 0);
  X509* last = sk_X509_value(chain, depth - 1);
  bool self_signed = (X509_NAME_cmp(
      X509_get_subject_name(last), X509_get_issuer_name(last)) == 0);

  std::cout << "\nSigned by (direct CA) : " << bsl_dn(X509_get_issuer_name(leaf)) << "\n";
  if (self_signed)
    std::cout << "Root CA               : " << bsl_dn(X509_get_subject_name(last)) << "\n";
  else
    std::cout << "Root CA (not in chain): " << bsl_dn(X509_get_issuer_name(last)) << "\n";
}

// ---------------------------------------------------------------------------

int main(int argc, char* argv[])
{
  absl::SetProgramUsageMessage(
      "Print which CA signed a host's TLS certificate (BoringSSL backend).\n"
      "  ca_chk_bsl --host www.cnn.com [--port 443] [--verbose]\n"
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

  ns::context conf(ns::context::tls_client);
  boost::system::error_code ec;
  // verify_none: handshake always succeeds so we can inspect any cert chain.
  conf.set_verify_mode(ns::context::verify_none, ec);
  load_ca<ns>(conf, ca_file, ca_dir);  // informational; verification not used

  run(conf, host, port, verbose);
  return 0;
}
