/*
 * ca_list_mbt: load a CA PEM bundle or directory and print certificate info.
 *              mbedTLS backend.
 *
 * Usage:
 *   ca_list_mbt [--ca_file bundle.pem | --ca_dir /etc/ssl/certs] [--verbose]
 *   (default: load the OS system trust store)
 */

#include <iostream>
#include <string>

#include "absl/flags/flag.h"
#include "absl/flags/parse.h"
#include "absl/flags/usage.h"

// No PSA crypto init needed — cert parsing only, no TLS handshake ops.
#include "mbedtls/x509_crt.h"

#include "ca_list_common.hpp"

// ---------------------------------------------------------------------------

static std::string mbt_dn(const mbedtls_x509_name* dn)
{
  char buf[512];
  int n = mbedtls_x509_dn_gets(buf, sizeof(buf), dn);
  return n > 0 ? std::string(buf, static_cast<std::size_t>(n)) : "<error>";
}

static void mbt_print_cert(const mbedtls_x509_crt* crt, int idx, bool verbose)
{
  std::cout << "[" << idx << "] subject : " << mbt_dn(&crt->subject) << "\n"
            << "     issuer  : " << mbt_dn(&crt->issuer) << "\n";
  if (verbose) {
    char info[4096];
    mbedtls_x509_crt_info(info, sizeof(info) - 1, "     ", crt);
    std::cout << info << "\n";
  }
}

// Load from file or directory, print each cert, return count or -1 on error.
static int list(const std::string& ca_file, const std::string& ca_dir,
                bool verbose)
{
  mbedtls_x509_crt chain;
  mbedtls_x509_crt_init(&chain);

  if (!ca_file.empty()) {
    int ret = mbedtls_x509_crt_parse_file(&chain, ca_file.c_str());
    if (ret < 0) {
      std::cerr << "Failed to parse '" << ca_file << "': ret=" << ret << "\n";
      mbedtls_x509_crt_free(&chain);
      return -1;
    }
  } else {
    int ret = mbedtls_x509_crt_parse_path(&chain, ca_dir.c_str());
    if (ret < 0) {
      std::cerr << "Failed to load dir '" << ca_dir << "': ret=" << ret << "\n";
      mbedtls_x509_crt_free(&chain);
      return -1;
    }
    if (ret > 0)
      std::cerr << "Warning: " << ret << " file(s) in dir could not be parsed\n";
  }

  int idx = 0;
  for (const mbedtls_x509_crt* c = &chain; c && c->raw.p; c = c->next)
    mbt_print_cert(c, idx++, verbose);

  mbedtls_x509_crt_free(&chain);
  return idx;
}

// ---------------------------------------------------------------------------

int main(int argc, char* argv[])
{
  absl::SetProgramUsageMessage(
      "List certificates in a PEM bundle or directory (mbedTLS backend).\n"
      "  ca_list_mbt [--ca_file bundle.pem | --ca_dir /etc/ssl/certs] [--verbose]\n"
      "  (default: load the OS system trust store)");
  absl::ParseCommandLine(argc, argv);

  std::string ca_file = absl::GetFlag(FLAGS_ca_file);
  std::string ca_dir  = absl::GetFlag(FLAGS_ca_dir);
  const bool  verbose = absl::GetFlag(FLAGS_verbose);

  if (!ca_file.empty() && !ca_dir.empty()) {
    std::cerr << "Error: --ca_file and --ca_dir are mutually exclusive.\n";
    return 1;
  }

  std::string source;
  if (!ca_file.empty()) {
    source = "file: " + ca_file;
  } else if (!ca_dir.empty()) {
    source = "dir: " + ca_dir;
  } else {
    auto [sys_file, sys_dir] = find_system_ca();
    if (sys_file.empty() && sys_dir.empty()) {
      std::cerr << "Error: no system CA store found; use --ca_file or --ca_dir.\n";
      return 1;
    }
    ca_file = sys_file;
    ca_dir  = sys_dir;
    source  = "system: " + (ca_file.empty() ? ca_dir : ca_file);
  }
  std::cout << "Source  : " << source << "  [mbedTLS]\n\n";

  int total = list(ca_file, ca_dir, verbose);
  if (total >= 0)
    std::cout << "\nTotal: " << total << " certificate(s)\n";

  return total >= 0 ? 0 : 1;
}
