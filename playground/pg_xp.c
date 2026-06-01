/*
pg_xp.c

*/

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define _BUF_DUMP_SZ_RQD(n) ((75 + sizeof("\n")) * ((n + 15) >> 4))

#define PRINT_BUF(__b, __sz)  \
do { char buf[_BUF_DUMP_SZ_RQD(__sz)]; \
} while (0)

static inline uint16_t xpl_htons( uint16_t x )
{
	return (x>>8) | (x<<8);
}


int main(void)
{
	int nx[5] = {1, 2};
	printf("%d %d %d\n", nx[0], nx[1], nx[4]);
	uint16_t ny = 4789;
	printf("%u, %u\n", ny, xpl_htons(ny));

	char *pe = NULL;
	long ni = strtol("123x", &pe, 10);
	printf("%ld, %s\n", ni, pe);

	const char *px = "     ";
	ni = strtol(px, &pe, 10);
	printf("%ld, %p, %p\n", ni, px, pe);

	return 0;
}
