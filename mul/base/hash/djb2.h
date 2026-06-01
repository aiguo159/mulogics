/**
@defgroup mulHash Hash Functions

@ingroup mulBase
*/

/**
@file djb2.h

@brief Hash function that was proposed by Daniel J Bernstein originally.

References:

http://www.cse.yorku.ca/~oz/hash.html
https://stackoverflow.com/questions/10696223/reason-for-5381-number-in-djb-hash-function
https://medium.com/@khorvath3327/breaking-daniel-j-bernsteins-algorithm-2536e545d9c6

@ingroup mulHash
*/

#ifndef MUL_BASE_HASH_DJB2_H_
#define MUL_BASE_HASH_DJB2_H_

#include <stdint.h>

#ifdef __cplusplus
namespace mul {
extern "C" {
#endif

#define MUL_HASH_DJB2_MAGIC 5381

/// Calculates incremental hash value with new char c,
/// based on existing hash value of h.
inline uint32_t hash_djb2_next_ch(uint32_t h, char c)
{
  return ((h << 5) + h) ^ ((uint32_t)c);
}

/// Calculates hash of null-terminated string s, with initial "seed" of h.
inline uint32_t hash_djb2_str_sd(uint32_t h, const char *s)
{
  unsigned int i;
  for (i = 0; s[i]; ++i) { h = hash_djb2_next_ch(h, s[i]); }
  return h;
}

/// Calculates hash of null-terminated string s,
/// using seed of MUL_HASH_DJB2_MAGIC.
inline uint32_t hash_djb2_str_m(const char *s)
{
  return hash_djb2_str_sd(MUL_HASH_DJB2_MAGIC, s);
}

/// Calculates hash of the first n-bytes of string s, with initial "seed" of h.
inline uint32_t hash_djb2_ns_sd(uint32_t h, const char *s, unsigned int n)
{
  unsigned int i;
  for (i = 0; i < n; ++i) { h = hash_djb2_next_ch(h, s[i]); }
  return h;
}

/// Calculates hash of the first n-bytes of string s,
/// using seed of MUL_HASH_DJB2_MAGIC.
inline uint32_t hash_djb2_ns_m(const char *s, unsigned int n)
{
  return hash_djb2_ns_sd(MUL_HASH_DJB2_MAGIC, s, n);
}

#ifdef __cplusplus
}  // extern "C"
}  // namespace mul
#endif

#endif  // MUL_BASE_HASH_DJB2_H_
