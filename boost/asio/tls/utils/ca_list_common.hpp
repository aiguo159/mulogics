//
// utils/ca_list_common.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~~
//
// Shared flag declarations and find_system_ca() for ca_list_mbt / ca_list_bsl.
//

#pragma once

#include <filesystem>
#include <string>
#include <utility>

#include "absl/flags/declare.h"

ABSL_DECLARE_FLAG(std::string, ca_file);
ABSL_DECLARE_FLAG(std::string, ca_dir);
ABSL_DECLARE_FLAG(bool,        verbose);

// ---------------------------------------------------------------------------
// Locate the OS system CA trust store.
// Returns {file, ""} on Linux/Android-dir or {"", dir} on Android,
// or {"", ""} if not found / not supported on this platform.
// ---------------------------------------------------------------------------

inline std::pair<std::string, std::string> find_system_ca()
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
