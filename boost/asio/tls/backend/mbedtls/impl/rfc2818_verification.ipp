//
// tls/impl/rfc2818_verification.ipp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//
// Adopted from ssl/impl/rfc2818_verification.ipp with the following copyright:
//
// Copyright (c) 2003-2018 Christopher M. Kohlhoff (chris at kohlhoff dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef BOOST_ASIO_TLS_BACKEND_MBEDTLS_IMPL_RFC2818_VERIFICATION_IPP
#define BOOST_ASIO_TLS_BACKEND_MBEDTLS_IMPL_RFC2818_VERIFICATION_IPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>

#include <cctype>
#include <cstring>

#include <boost/asio/detail/push_options.hpp>
#include <boost/asio/ip/address.hpp>

#include "mbedtls/x509_crt.h"
#include "mbedtls/x509.h"
#include "mbedtls/oid.h"

#include "boost/asio/tls/backend/mbedtls/rfc2818_verification.hpp"

namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace mbedtls {

bool rfc2818_verification::operator()(
    bool preverified, verify_context& ctx) const
{
  if (!preverified)
    return false;

  // Only check the leaf certificate (depth 0)
  if (ctx.depth() > 0)
    return true;

  mbedtls_x509_crt *crt = ctx.native_handle();
  if (!crt)
    return false;

  // Check if host is an IP address
  boost::system::error_code ec;
  ip::address address = ip::make_address(host_, ec);
  bool is_address = !ec;

  // Check Subject Alternative Names first
  bool has_san = false;
  const mbedtls_x509_sequence *cur = &crt->subject_alt_names;
  while (cur != nullptr && cur->buf.p != nullptr) {
    has_san = true;
    mbedtls_x509_subject_alternative_name san;
    int ret = mbedtls_x509_parse_subject_alt_name(&cur->buf, &san);
    if (ret == 0) {
      if (!is_address && san.type == MBEDTLS_X509_SAN_DNS_NAME) {
        const char *name = (const char *)san.san.unstructured_name.p;
        std::size_t len = san.san.unstructured_name.len;
        if (match_pattern(name, len, host_.c_str())) {
          mbedtls_x509_free_subject_alt_name(&san);
          return true;
        }
      } else if (is_address && san.type == MBEDTLS_X509_SAN_IP_ADDRESS) {
        const unsigned char *ip = san.san.unstructured_name.p;
        std::size_t ip_len = san.san.unstructured_name.len;
        if (address.is_v4() && ip_len == 4) {
          auto bytes = address.to_v4().to_bytes();
          if (std::memcmp(bytes.data(), ip, 4) == 0) {
            mbedtls_x509_free_subject_alt_name(&san);
            return true;
          }
        } else if (address.is_v6() && ip_len == 16) {
          auto bytes = address.to_v6().to_bytes();
          if (std::memcmp(bytes.data(), ip, 16) == 0) {
            mbedtls_x509_free_subject_alt_name(&san);
            return true;
          }
        }
      }
      mbedtls_x509_free_subject_alt_name(&san);
    }
    cur = cur->next;
  }

  // Fallback to Common Name only if no SANs present and explicit opt-in
  if (allow_cn_ && !has_san && !is_address) {
    const mbedtls_x509_name *name = &crt->subject;
    const char *cn_val = nullptr;
    size_t cn_len = 0;
    while (name != nullptr) {
      if (MBEDTLS_OID_CMP(MBEDTLS_OID_AT_CN, &name->oid) == 0) {
        cn_val = (const char *)name->val.p;
        cn_len = name->val.len;
      }
      name = name->next;
    }
    if (cn_val && cn_len > 0 && cn_len < 256) {
      if (match_pattern(cn_val, cn_len, host_.c_str()))
        return true;
    }
  }

  return false;
}

bool rfc2818_verification::match_pattern(const char* pattern,
    std::size_t pattern_length, const char* host)
{
  using namespace std; // For tolower.

  const char* p = pattern;
  const char* p_end = p + pattern_length;
  const char* h = host;

  const char* p_fallback = nullptr;
  const char* h_fallback = nullptr;

  while (*h)
  {
    if (p != p_end && *p == '*')
    {
      // Wildcard found. Mark the fallback positions.
      // Wilcards match within a single domain label so they shouldn't cross '.'
      p_fallback = ++p;
      h_fallback = h;
    }
    else if (p != p_end && tolower(*p) == tolower(*h))
    {
      // Exact char match, advance both.
      ++p;
      ++h;
    }
    else if (p_fallback)
    {
      // Mismatch, but we have a fallback pointer from a previous wildcard.
      // If the current character is a dot, the wildcard cannot consume it.
      if (*h_fallback == '.')
        return false;
      
      // Advance the host pointer slightly and reset pattern pointer 
      // back to immediately after the wildcard.
      p = p_fallback;
      h = ++h_fallback;
    }
    else
    {
      // Mismatch and no fallback state.
      return false;
    }
  }

  // Allow trailing wildcards by consuming them.
  while (p != p_end && *p == '*')
    ++p;

  return p == p_end && !*h;
}

} // namespace mbedtls
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_BACKEND_MBEDTLS_IMPL_RFC2818_VERIFICATION_IPP
