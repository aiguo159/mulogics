/*
 * ca_list: load a CA PEM bundle or directory and print info for each certificate.
 *
 * Usage:
 *   ca_list [--ca_file /path/to/bundle.pem | --ca_dir /path/to/certs/]
 *           [--backend mbt|bsl] [--verbose]
 *
 * Exactly one of --ca_file or --ca_dir must be given.
 * --verbose prints the full certificate details for each entry.
 */

#include <filesystem>
#include <iostream>
#include <string>

#include "absl/flags/flag.h"
#include "absl/flags/parse.h"
#include "absl/flags/usage.h"

// mbedTLS cert parsing — no PSA crypto init needed (parsing only, no TLS ops).
#include "mbedtls/x509_crt.h"

// BoringSSL cert parsing.
#include "openssl/bio.h"
#include "openssl/err.h"
#include "openssl/pem.h"
#include "openssl/x509.h"

// ---------------------------------------------------------------------------

ABSL_FLAG(std::string, ca_file, "",
          "PEM bundle file to list (may contain multiple certificates)");
ABSL_FLAG(std::string, ca_dir, "",
          "Directory of PEM certificate files to list");
ABSL_FLAG(std::string, backend, "mbt",
          "Certificate parsing backend: mbt (mbedTLS) or bsl (BoringSSL)");
ABSL_FLAG(bool, verbose, false,
          "Print full certificate details for each entry");

// ---------------------------------------------------------------------------
// mbedTLS helpers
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

// Load from file or directory, walk the parsed chain, return cert count or -1.
static int mbt_list(const std::string& ca_file, const std::string& ca_dir,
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

// Read all PEM certs from an open BIO and print each; return count loaded.
static int bsl_list_bio(BIO* bio, int start_idx, bool verbose)
{
  int idx = start_idx;
  while (X509* crt = PEM_read_bio_X509(bio, nullptr, nullptr, nullptr)) {
    bsl_print_cert(crt, idx++, verbose);
    X509_free(crt);
  }
  // PEM_read_bio_X509 sets an error at EOF; clear it so callers aren't confused.
  ERR_clear_error();
  return idx - start_idx;
}

static int bsl_list_file(const std::string& path, int start_idx, bool verbose)
{
  BIO* bio = BIO_new_file(path.c_str(), "r");
  if (!bio) {
    ERR_clear_error();
    std::cerr << "Cannot open '" << path << "'\n";
    return 0;
  }
  int n = bsl_list_bio(bio, start_idx, verbose);
  BIO_free(bio);
  return n;
}

static int bsl_list(const std::string& ca_file, const std::string& ca_dir,
                    bool verbose)
{
  if (!ca_file.empty())
    return bsl_list_file(ca_file, 0, verbose);

  // Directory: iterate regular files and attempt to parse each as PEM.
  namespace fs = std::filesystem;
  int total = 0;
  std::error_code ec;
  for (const auto& entry : fs::directory_iterator(ca_dir, ec)) {
    if (ec) { std::cerr << "directory error: " << ec.message() << "\n"; break; }
    if (!entry.is_regular_file()) continue;
    total += bsl_list_file(entry.path().string(), total, verbose);
  }
  return total;
}

// ---------------------------------------------------------------------------
// Locate the system CA trust store: returns {file, dir} with one non-empty,
// or {"", ""} if not found on this platform.
// ---------------------------------------------------------------------------

static std::pair<std::string, std::string> find_system_ca()
{
#if defined(__ANDROID__)
  return {"", "/system/etc/security/cacerts"};
#elif defined(__linux__)
  static const char* const kBundles[] = {
    "/etc/ssl/certs/ca-certificates.crt",  // Debian / Ubuntu / Raspbian
    "/etc/pki/tls/certs/ca-bundle.crt",    // RHEL / Fedora / CentOS
    "/etc/ssl/ca-bundle.pem",              // openSUSE
    "/etc/ssl/cert.pem",                   // Alpine Linux
    nullptr
  };
  for (const char* const* p = kBundles; *p; ++p) {
    std::error_code ec;
    if (std::filesystem::exists(*p, ec) && !ec)
      return {*p, ""};
  }
  return {"", ""};
#else
  return {"", ""};
#endif
}

// ---------------------------------------------------------------------------

int main(int argc, char* argv[])
{
  absl::SetProgramUsageMessage(
      "List certificates in a PEM bundle or directory.\n"
      "  ca_list [--ca_file bundle.pem | --ca_dir /etc/ssl/certs]\n"
      "          [--backend mbt|bsl] [--verbose]\n"
      "  (default: load the OS system trust store)");
  absl::ParseCommandLine(argc, argv);

  std::string ca_file = absl::GetFlag(FLAGS_ca_file);
  std::string ca_dir  = absl::GetFlag(FLAGS_ca_dir);
  const std::string backend = absl::GetFlag(FLAGS_backend);
  const bool        verbose = absl::GetFlag(FLAGS_verbose);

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
      std::cerr << "Error: no system CA store found;"
                   " use --ca_file or --ca_dir.\n";
      return 1;
    }
    ca_file = sys_file;
    ca_dir  = sys_dir;
    source  = "system: " + (ca_file.empty() ? ca_dir : ca_file);
  }
  std::cout << "Source  : " << source << "  [" << backend << "]\n\n";

  int total = -1;
  if (backend == "mbt")
    total = mbt_list(ca_file, ca_dir, verbose);
  else if (backend == "bsl")
    total = bsl_list(ca_file, ca_dir, verbose);
  else {
    std::cerr << "Unknown backend '" << backend << "'. Use mbt or bsl.\n";
    return 1;
  }

  if (total >= 0)
    std::cout << "\nTotal: " << total << " certificate(s)\n";

  return total >= 0 ? 0 : 1;
}
