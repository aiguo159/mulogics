/**
@file mix_bits.c

@ingroup mulBase

*/

#include "mul/base/mix_bits.h"

uint32_t mul_mix32(uint32_t a, uint32_t b, uint32_t c)
{
	a -= b; a -= c; a ^= (c>>21);
	b -= c; b -= a; b ^= (a<<5);
	c -= a; c -= b; c ^= (b>>4);
	a -= b; a -= c; a ^= (c>>19);
	b -= c; b -= a; b ^= (a<<11);
	c -= a; c -= b; c ^= (b>>2);
	a -= b; a -= c; a ^= (c>>17);

	return c;
}

uint64_t mul_mix64(uint64_t a, uint64_t b, uint64_t c)
{
	a -= b; a -= c; a ^= (c>>43);
	b -= c; b -= a; b ^= (a<<9);
	c -= a; c -= b; c ^= (b>>8);
	a -= b; a -= c; a ^= (c>>38);
	b -= c; b -= a; b ^= (a<<23);
	c -= a; c -= b; c ^= (b>>5);
	a -= b; a -= c; a ^= (c>>35);
	b -= c; b -= a; b ^= (a<<49);
	c -= a; c -= b; c ^= (b>>11);
	a -= b; a -= c; a ^= (c>>12);
	b -= c; b -= a; b ^= (a<<18);
	c -= a; c -= b; c ^= (b>>22);

	return c;
}
