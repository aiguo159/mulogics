
#include "mul/base/hash/djb2.h"

extern inline uint32_t hash_djb2_next_ch(uint32_t h, char c);

extern inline uint32_t hash_djb2_str_sd(uint32_t h, const char *s);

extern inline uint32_t hash_djb2_str_m(const char *s);

extern inline uint32_t hash_djb2_ns_sd(uint32_t h, const char *s, unsigned int n);

extern inline uint32_t hash_djb2_ns_m(const char *s, unsigned int n);
