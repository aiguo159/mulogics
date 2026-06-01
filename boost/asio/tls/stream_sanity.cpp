/*
 * TLS stream sanity test — synchronous.
 * Supports both mbedTLS and BoringSSL backends via --backend mbt|bsl.
 * Usage: stream_sanity [--backend mbt|bsl] [-d|--dump] [host [port]]
 */

#include <cstdint>
#include <iostream>
#include <string>

#include <boost/asio/connect.hpp>
#include <boost/asio/ip/tcp.hpp>

#include "boost/asio/tls_mbedtls.hpp"
#include "boost/asio/tls_boringssl.hpp"
#include "boost/asio/tls/certs/google_cert_v3.hpp"
#include "boost/asio/tls/certs/digicert_ha_ev_root_ca.hpp"

// mbedTLS peer-cert introspection — only compiled in the mbedtls if constexpr branch.
#include "mbedtls/ssl.h"
#include "mbedtls/x509_crt.h"
#include "psa/crypto.h"

namespace tls = boost::asio::tls;

template <typename Backend>
void run_session(typename Backend::context_type& conf,
                 const std::string& host, const std::string& port, bool dump)
{
  boost::asio::io_context ioc;
  boost::asio::ip::tcp::resolver resolver{ioc};
  tls::stream<boost::asio::ip::tcp::socket, Backend> stream(ioc);

  boost::system::error_code ec;
  stream.setup(&conf, host.c_str(), ec);
  if (ec) {
    std::cerr << "[" << Backend::name << "] setup: " << ec.message() << "\n";
    return;
  }

  auto results = resolver.resolve(host, port, ec);
  if (ec) {
    std::cerr << "[" << Backend::name << "] resolve: " << ec.message() << "\n";
    return;
  }

  std::cout << "Connecting and performing TLS handshake ... " << std::flush;
  stream.connect(results.begin(), results.end(), ec);
  if (ec) {
    std::cerr << "failed: " << ec.message() << "\n";
    return;
  }
  std::cout << "ok\n";

  if constexpr (Backend::backend == tls::backend_id::mbedtls) {
    auto* ssl = stream.get_native_handle();
    uint32_t flags = mbedtls_ssl_get_verify_result(ssl);
    if (flags != 0) {
      char vrfy[512];
      mbedtls_x509_crt_verify_info(vrfy, sizeof(vrfy), "  ! ", flags);
      std::cerr << "Certificate verification FAILED:\n" << vrfy << "\n";
    } else {
      std::cout << "Peer certificate verification: ok\n";
    }
    if (const mbedtls_x509_crt* crt = mbedtls_ssl_get_peer_cert(ssl)) {
      char info[1024];
      mbedtls_x509_crt_info(info, sizeof(info) - 1, "  ", crt);
      std::cout << "Peer certificate:\n" << info << "\n";
    }
  }

  const std::string request =
      "GET / HTTP/1.1\r\nHost: " + host + "\r\nConnection: close\r\n\r\n";
  std::size_t nw = stream.write_some(boost::asio::buffer(request), ec);
  if (ec) {
    std::cerr << "write: " << ec.message() << "\n";
    return;
  }
  std::cout << "> Wrote " << nw << " bytes\n";

  std::cout << "< Reading from server:\n";
  std::string buf(4096, '\0');
  std::size_t tot = 0;
  for (;;) {
    std::size_t nr = stream.read_some(boost::asio::buffer(buf), ec);
    if (ec) {
      if (ec == boost::asio::error::eof)
        std::cout << "EOF, total=" << tot << " bytes\n";
      else
        std::cerr << "read: " << ec.message() << ", total=" << tot << "\n";
      break;
    }
    tot += nr;
    if (dump)
      std::cout.write(buf.data(), static_cast<std::streamsize>(nr));
    else
      std::cout << "  read: " << nr << " bytes\n";
  }
}

int main(int argc, const char* argv[])
{
  std::string backend_flag = "mbt";
  std::string host         = "www.google.com";
  std::string port         = "443";
  bool dump                = false;
  int pos_args             = 0;

  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "-d" || arg == "--dump") {
      dump = true;
    } else if ((arg == "--backend" || arg == "-b") && i + 1 < argc) {
      backend_flag = argv[++i];
    } else {
      if (pos_args == 0) host = arg;
      else if (pos_args == 1) port = arg;
      ++pos_args;
    }
  }

  if (backend_flag == "mbt") {
    if (psa_crypto_init() != PSA_SUCCESS) {
      std::cerr << "psa_crypto_init() failed\n";
      return 1;
    }
    using ns = boost::asio::tls_mbedtls;
    ns::context conf;
    if (!conf.setup(ns::endpoint_type::tls_client,
                    ns::context::verify_optional, 3000, "stream_sanity")) {
      std::cerr << "mbedTLS context setup failed\n";
      return 1;
    }
    if (conf.add_ca_cert(
            reinterpret_cast<const unsigned char*>(google_cert_v3),
            sizeof(google_cert_v3)) < 0) {
      std::cerr << "Failed to load google_cert_v3\n";
      return 1;
    }
    if (conf.add_ca_cert(
            reinterpret_cast<const unsigned char*>(digicert_ha_ev_root_ca),
            sizeof(digicert_ha_ev_root_ca)) < 0) {
      std::cerr << "Failed to load digicert_ha_ev_root_ca\n";
      return 1;
    }
    run_session<boost::asio::tls::backend::mbedtls_backend>(conf, host, port, dump);

  } else if (backend_flag == "bsl") {
    using ns = boost::asio::tls_boringssl;
    ns::context conf(ns::context::tls_client);
    boost::system::error_code ec;
    conf.set_verify_mode(ns::context::verify_peer, ec);
    if (ec) { std::cerr << "set_verify_mode: " << ec.message() << "\n"; return 1; }
    conf.add_certificate_authority(
        boost::asio::buffer(google_cert_v3, sizeof(google_cert_v3)), ec);
    if (ec) { std::cerr << "add CA (google): " << ec.message() << "\n"; return 1; }
    conf.add_certificate_authority(
        boost::asio::buffer(digicert_ha_ev_root_ca, sizeof(digicert_ha_ev_root_ca)), ec);
    if (ec) { std::cerr << "add CA (digicert): " << ec.message() << "\n"; return 1; }
    run_session<boost::asio::tls::backend::boringssl_backend>(conf, host, port, dump);

  } else {
    std::cerr << "Unknown backend '" << backend_flag
              << "'. Use --backend mbt or --backend bsl.\n";
    return 1;
  }

  return 0;
}
