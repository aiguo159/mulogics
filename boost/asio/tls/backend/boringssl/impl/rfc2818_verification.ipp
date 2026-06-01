//
// bsl/impl/rfc2818_verification.ipp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//
// API Compatible BoringSSL wrapper for Boost.Asio
//

#ifndef BOOST_ASIO_TLS_BACKEND_BORINGSSL_IMPL_RFC2818_VERIFICATION_IPP
#define BOOST_ASIO_TLS_BACKEND_BORINGSSL_IMPL_RFC2818_VERIFICATION_IPP

#if defined(_MSC_VER) && (_MSC_VER >= 1200)
# pragma once
#endif // defined(_MSC_VER) && (_MSC_VER >= 1200)

#include <boost/asio/detail/config.hpp>

#include <cctype>
#include <cstring>

#include "boost/asio/tls/backend/boringssl/rfc2818_verification.hpp"
#include <vector>
#include <openssl/x509v3.h>
#include <openssl/err.h>

#include <boost/asio/detail/push_options.hpp>
#include <boost/asio/ip/address.hpp>


namespace boost {
namespace asio {
namespace tls {
namespace backend {
namespace boringssl {

bool rfc2818_verification::operator()(
    bool preverified, verify_context& ctx) const
{
  if (!preverified)
    return false;

  X509_STORE_CTX* cert_ctx = ctx.native_handle();
  if (!cert_ctx)
    return false;

  // Only check the leaf certificate
  if (X509_STORE_CTX_get_error_depth(cert_ctx) > 0)
    return true;

  X509* cert = X509_STORE_CTX_get_current_cert(cert_ctx);
  if (!cert)
    return false;

  boost::system::error_code ec;
  ip::address address = ip::make_address(host_, ec);
  bool is_address = !ec;

  bool has_san = false;
  
  // Extension: Subject Alternative Names
  int ext_idx = X509_get_ext_by_NID(cert, NID_subject_alt_name, -1);
  if (ext_idx >= 0)
  {
    X509_EXTENSION* ext = X509_get_ext(cert, ext_idx);
    if (ext)
    {
      GENERAL_NAMES* gens = static_cast<GENERAL_NAMES*>(
          X509V3_EXT_d2i(ext));
      if (gens)
      {
        has_san = true;
        for (std::size_t i = 0; i < sk_GENERAL_NAME_num(gens); ++i)
        {
          GENERAL_NAME* gen = sk_GENERAL_NAME_value(gens, i);
          if (!is_address && gen->type == GEN_DNS)
          {
            ASN1_STRING* asn1_str = gen->d.dNSName;
            const char* name = reinterpret_cast<const char*>(ASN1_STRING_get0_data(asn1_str));
            std::size_t len = ASN1_STRING_length(asn1_str);
            if (match_pattern(name, len, host_.c_str()))
            {
              GENERAL_NAMES_free(gens);
              return true;
            }
          }
          else if (is_address && gen->type == GEN_IPADD)
          {
            ASN1_STRING* asn1_str = gen->d.iPAddress;
            const unsigned char* ip = ASN1_STRING_get0_data(asn1_str);
            std::size_t ip_len = ASN1_STRING_length(asn1_str);
            if (address.is_v4() && ip_len == 4)
            {
              auto bytes = address.to_v4().to_bytes();
              if (std::memcmp(bytes.data(), ip, 4) == 0)
              {
                GENERAL_NAMES_free(gens);
                return true;
              }
            }
            else if (address.is_v6() && ip_len == 16)
            {
              auto bytes = address.to_v6().to_bytes();
              if (std::memcmp(bytes.data(), ip, 16) == 0)
              {
                GENERAL_NAMES_free(gens);
                return true;
              }
            }
          }
        }
        GENERAL_NAMES_free(gens);
      }
    }
  }

  // Fallback to Common Name only if no SANs present and explicit opt-in
  if (allow_cn_ && !has_san && !is_address)
  {
    X509_NAME* subject_name = X509_get_subject_name(cert);
    if (subject_name)
    {
      int loc = X509_NAME_get_index_by_NID(subject_name, NID_commonName, -1);
      if (loc >= 0)
      {
        X509_NAME_ENTRY* entry = X509_NAME_get_entry(subject_name, loc);
        if (entry)
        {
          ASN1_STRING* cn_str = X509_NAME_ENTRY_get_data(entry);
          if (cn_str)
          {
            const char* cn_val = reinterpret_cast<const char*>(ASN1_STRING_get0_data(cn_str));
            std::size_t cn_len = ASN1_STRING_length(cn_str);
            if (cn_val && cn_len > 0 && cn_len < 256)
            {
              if (match_pattern(cn_val, cn_len, host_.c_str()))
                return true;
            }
          }
        }
      }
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
    if (p != p_end && *p == '*' && p == pattern)
    {
      // Wildcard found at the very beginning of the pattern (leftmost label).
      // Mark the fallback positions.
      // Wildcards match within a single domain label so they shouldn't cross '.'
      p_fallback = ++p;
      h_fallback = h;
    }
    else if (p != p_end && *p == '*')
    {
      // Wildcard found anywhere else, which is not permitted by RFC 6125.
      // It must be treated as a literal character, but domains don't contain '*'.
      return false;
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

} // namespace boringssl
} // namespace backend
} // namespace tls
} // namespace asio
} // namespace boost

#include <boost/asio/detail/pop_options.hpp>

#endif // BOOST_ASIO_TLS_BACKEND_BORINGSSL_IMPL_RFC2818_VERIFICATION_IPP
