// utils/ca_list_common.cpp — flag definitions shared by ca_list_mbt and ca_list_bsl.

#include "absl/flags/flag.h"

ABSL_FLAG(std::string, ca_file, "",
          "PEM bundle file to list (may contain multiple certificates)");
ABSL_FLAG(std::string, ca_dir, "",
          "Directory of PEM certificate files to list");
ABSL_FLAG(bool, verbose, false,
          "Print full certificate details for each entry");
