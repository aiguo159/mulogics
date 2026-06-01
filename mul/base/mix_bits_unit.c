#include "mul/base/mix_bits.h"
#include "mul/base/unit.h"

TEST_FN(mix_bits, basic, eMulUtContinueOnFail, {
	uint32_t a32 = 0x12345678;
	uint32_t b32 = 0x9ABCDEF0;
	uint32_t c32 = 0x11223344;
	
	uint32_t res32 = mul_mix32(a32, b32, c32);
	// Basic deterministic checks
	TEST_TRUE(res32 != 0);
	TEST_EQ(res32, mul_mix32(a32, b32, c32));
	
	// Avalanche checks (1 bit/value change should totally change the hash)
	TEST_TRUE(res32 != mul_mix32(a32 + 1, b32, c32));
	TEST_TRUE(res32 != mul_mix32(a32, b32 + 1, c32));
	TEST_TRUE(res32 != mul_mix32(a32, b32, c32 + 1));

	uint64_t a64 = 0x123456789ABCDEF0ULL;
	uint64_t b64 = 0x1122334455667788ULL;
	uint64_t c64 = 0x0FEDCBA987654321ULL;
	
	uint64_t res64 = mul_mix64(a64, b64, c64);
	// Basic deterministic checks
	TEST_TRUE(res64 != 0);
	TEST_EQ(res64, mul_mix64(a64, b64, c64));
	
	// Avalanche checks
	TEST_TRUE(res64 != mul_mix64(a64 + 1, b64, c64));
	TEST_TRUE(res64 != mul_mix64(a64, b64 + 1, c64));
	TEST_TRUE(res64 != mul_mix64(a64, b64, c64 + 1));
})
