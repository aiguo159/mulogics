// utils/ca_chk_common.cpp — flag definitions shared by ca_chk_mbt and ca_chk_bsl.

#include "absl/flags/flag.h"

ABSL_FLAG(std::string, host, "",    "Hostname to inspect (required)");
ABSL_FLAG(std::string, port, "443", "Port (default: 443)");
ABSL_FLAG(bool,        verbose, false,
          "Print full details for each cert in the chain");
ABSL_FLAG(std::string, ca_file, "",
          "PEM bundle file to use as trust store (overrides system default)");
ABSL_FLAG(std::string, ca_dir, "",
          "Directory of PEM cert files to use as trust store"
          " (overrides system default)");
