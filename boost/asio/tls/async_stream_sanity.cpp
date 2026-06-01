/*
 * TLS async stream sanity test.
 * Supports both mbedTLS and BoringSSL backends via --backend mbt|bsl.
 * Usage: async_stream_sanity [--backend mbt|bsl] [-d|--dump] [host [port]]
 *
 * Uses boost::asio::awaitable coroutines throughout — no nested lambdas,
 * no manual heap allocation for read state.
 */

#include <cstdint>
#include <exception>
#include <iostream>
#include <string>

#include <boost/asio/awaitable.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/asio/write.hpp>

#include "boost/asio/tls_mbedtls.hpp"
#include "boost/asio/tls_boringssl.hpp"
#include "boost/asio/tls/certs/google_cert_v3.hpp"
#include "boost/asio/tls/certs/digicert_ha_ev_root_ca.hpp"

// mbedTLS peer-cert introspection — only compiled in the mbedtls if constexpr branch.
#include "mbedtls/ssl.h"
#include "mbedtls/x509_crt.h"
#include "psa/crypto.h"

namespace tls = boost::asio::tls;
using boost::asio::use_awaitable;

template <typename Backend>
boost::asio::awaitable<void> run_session(
    boost::asio::io_context& ioc,
    typename Backend::context_type* conf,
    std::string host, std::string port, bool dump)
{
  boost::asio::ip::tcp::resolver resolver{ioc};
  tls::stream<boost::asio::ip::tcp::socket, Backend> stream(ioc);

  boost::system::error_code ec;
  stream.setup(conf, host.c_str(), ec);
  if (ec) {
    std::cerr << "[" << Backend::name << "] setup: " << ec.message() << "\n";
    co_return;
  }

  auto results = co_await resolver.async_resolve(host, port, use_awaitable);

  std::cout << "TCP connecting ... " << std::flush;
  co_await boost::asio::async_connect(stream.next_layer(), results, use_awaitable);
  std::cout << "ok\n";

  std::cout << "TLS handshake ... " << std::flush;
  co_await stream.async_handshake(tls::handshake_type::client, use_awaitable);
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
  std::size_t nw = co_await boost::asio::async_write(
      stream, boost::asio::buffer(request), use_awaitable);
  std::cout << "> Wrote " << nw << " bytes\n";

  std::cout << "< Reading from server:\n";
  std::string response;
  try {
    co_await boost::asio::async_read(
        stream, boost::asio::dynamic_buffer(response), use_awaitable);
  } catch (const boost::system::system_error& e) {
    if (e.code() != boost::asio::error::eof) throw;
  }
  std::cout << "EOF, total=" << response.size() << " bytes\n";
  if (dump)
    std::cout << response;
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

  boost::asio::io_context ioc;
  std::exception_ptr ep;

  if (backend_flag == "mbt") {
    if (psa_crypto_init() != PSA_SUCCESS) {
      std::cerr << "psa_crypto_init() failed\n";
      return 1;
    }
    using ns = boost::asio::tls_mbedtls;
    ns::context conf;
    if (!conf.setup(ns::endpoint_type::tls_client,
                    ns::context::verify_optional, 3000, "async_stream_sanity")) {
      std::cerr << "mbedTLS context setup failed\n";
      return 1;
    }
    if (conf.add_ca_cert(
            reinterpret_cast<const unsigned char*>(google_cert_v3),
            sizeof(google_cert_v3)) < 0 ||
        conf.add_ca_cert(
            reinterpret_cast<const unsigned char*>(digicert_ha_ev_root_ca),
            sizeof(digicert_ha_ev_root_ca)) < 0) {
      std::cerr << "Failed to load CA certificates\n";
      return 1;
    }
    boost::asio::co_spawn(ioc,
        run_session<boost::asio::tls::backend::mbedtls_backend>(
            ioc, &conf, host, port, dump),
        [&ep](std::exception_ptr e) { ep = e; });
    ioc.run();

  } else if (backend_flag == "bsl") {
    using ns = boost::asio::tls_boringssl;
    ns::context conf(ns::context::tls_client);
    boost::system::error_code ec;
    conf.set_verify_mode(ns::context::verify_peer, ec);
    conf.add_certificate_authority(
        boost::asio::buffer(google_cert_v3, sizeof(google_cert_v3)), ec);
    conf.add_certificate_authority(
        boost::asio::buffer(digicert_ha_ev_root_ca, sizeof(digicert_ha_ev_root_ca)), ec);
    boost::asio::co_spawn(ioc,
        run_session<boost::asio::tls::backend::boringssl_backend>(
            ioc, &conf, host, port, dump),
        [&ep](std::exception_ptr e) { ep = e; });
    ioc.run();

  } else {
    std::cerr << "Unknown backend '" << backend_flag
              << "'. Use --backend mbt or --backend bsl.\n";
    return 1;
  }

  if (ep) {
    try {
      std::rethrow_exception(ep);
    } catch (const std::exception& e) {
      std::cerr << "Error: " << e.what() << "\n";
      return 1;
    }
  }

  return 0;
}
