//
// utils/ca_chk_common.hpp
// ~~~~~~~~~~~~~~~~~~~~~~~
//
// Shared flag declarations and load_ca<Ns> helper for ca_chk_mbt / ca_chk_bsl.
//

#pragma once

#include <iostream>
#include <string>

#include <boost/system/error_code.hpp>

#include "absl/flags/declare.h"

ABSL_DECLARE_FLAG(std::string, host);
ABSL_DECLARE_FLAG(std::string, port);
ABSL_DECLARE_FLAG(bool,        verbose);
ABSL_DECLARE_FLAG(std::string, ca_file);
ABSL_DECLARE_FLAG(std::string, ca_dir);

// ---------------------------------------------------------------------------
// load_ca<Ns>: load CA trust anchors into ctx.
// Ns must be a bundle struct (tls_mbedtls or tls_boringssl).
// Returns true on success, false with a warning on failure.
// ---------------------------------------------------------------------------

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
