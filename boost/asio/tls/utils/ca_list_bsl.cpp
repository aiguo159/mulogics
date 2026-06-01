/*
 * ca_list_bsl: load a CA PEM bundle or directory and print certificate info.
 *              BoringSSL backend.
 *
 * Usage:
 *   ca_list_bsl [--ca_file bundle.pem | --ca_dir /etc/ssl/certs] [--verbose]
 *   (default: load the OS system trust store)
 */

#include <filesystem>
#include <iostream>
#include <string>

#include "absl/flags/flag.h"
#include "absl/flags/parse.h"
#include "absl/flags/usage.h"

#include "openssl/bio.h"
#include "openssl/err.h"
#include "openssl/pem.h"
#include "openssl/x509.h"

#include "ca_list_common.hpp"

// ---------------------------------------------------------------------------

static std::string bsl_dn(X509_NAME* name)
{
  if (!name) return "<null>";
  char* s = X509_NAME_oneline(name, nullptr, 0);
  std::string result = s ? s : "<error>";
  OPENSSL_free(s);
  return result;
}

static void bsl_print_cert(X509* crt, int idx, bool verbose)
{
  std::cout << "[" << idx << "] subject : "
            << bsl_dn(X509_get_subject_name(crt)) << "\n"
            << "     issuer  : "
            << bsl_dn(X509_get_issuer_name(crt)) << "\n";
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

// Read all PEM certs from an open BIO, print each, return count.
static int list_bio(BIO* bio, int start_idx, bool verbose)
{
  int idx = start_idx;
  while (X509* crt = PEM_read_bio_X509(bio, nullptr, nullptr, nullptr)) {
    bsl_print_cert(crt, idx++, verbose);
    X509_free(crt);
  }
  ERR_clear_error();  // PEM_read_bio_X509 sets an error at EOF; clear it.
  return idx - start_idx;
}

static int list_file(const std::string& path, int start_idx, bool verbose)
{
  BIO* bio = BIO_new_file(path.c_str(), "r");
  if (!bio) {
    ERR_clear_error();
    std::cerr << "Cannot open '" << path << "'\n";
    return 0;
  }
  int n = list_bio(bio, start_idx, verbose);
  BIO_free(bio);
  return n;
}

static int list(const std::string& ca_file, const std::string& ca_dir,
                bool verbose)
{
  if (!ca_file.empty())
    return list_file(ca_file, 0, verbose);

  // Directory: iterate regular files and attempt to parse each as PEM.
  namespace fs = std::filesystem;
  int total = 0;
  std::error_code ec;
  for (const auto& entry : fs::directory_iterator(ca_dir, ec)) {
    if (ec) { std::cerr << "directory error: " << ec.message() << "\n"; break; }
    if (!entry.is_regular_file()) continue;
    total += list_file(entry.path().string(), total, verbose);
  }
  return total;
}

// ---------------------------------------------------------------------------

int main(int argc, char* argv[])
{
  absl::SetProgramUsageMessage(
      "List certificates in a PEM bundle or directory (BoringSSL backend).\n"
      "  ca_list_bsl [--ca_file bundle.pem | --ca_dir /etc/ssl/certs] [--verbose]\n"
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
  std::cout << "Source  : " << source << "  [BoringSSL]\n\n";

  int total = list(ca_file, ca_dir, verbose);
  if (total >= 0)
    std::cout << "\nTotal: " << total << " certificate(s)\n";

  return total >= 0 ? 0 : 1;
}
