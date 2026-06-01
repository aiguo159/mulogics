/**
@file nh_conv_unit.c

Unit tests for nh_conv.h byte order conversion functions and macros.
*/

#include "mul/base/xp/nh_conv.h"
#include "mul/base/ku_main.h"
#include "mul/base/simp_unit.h"

TEST_PREPARE(eMulUtContinueOnFail);

// Test values with known byte patterns
#define TEST_U16_HOST  0x1234u
#define TEST_U16_NET   0x3412u

#define TEST_U32_HOST  0x12345678u
#define TEST_U32_NET   0x78563412u

#define TEST_U64_HOST  0x123456789ABCDEF0ull
#define TEST_U64_NET   0xF0DEBC9A78563412ull

// Compile-time macro tests
TEST_FN(test_macros_compile_time,
#if MUL_PLTFM_ARCH_LITTLE_ENDIAN
	// On little-endian, macros should swap bytes
	TEST_EQ(TEST_U16_NET, MUL_HTON_U16(TEST_U16_HOST));
	TEST_EQ(TEST_U32_NET, MUL_HTON_U32(TEST_U32_HOST));
	TEST_EQ(TEST_U64_NET, MUL_HTON_U64(TEST_U64_HOST));

	// ntoh should produce the same result (symmetric)
	TEST_EQ(TEST_U16_HOST, MUL_NTOH_U16(TEST_U16_NET));
	TEST_EQ(TEST_U32_HOST, MUL_NTOH_U32(TEST_U32_NET));
	TEST_EQ(TEST_U64_HOST, MUL_NTOH_U64(TEST_U64_NET));
#else
	// On big-endian, macros should be identity
	TEST_EQ(TEST_U16_HOST, MUL_HTON_U16(TEST_U16_HOST));
	TEST_EQ(TEST_U32_HOST, MUL_HTON_U32(TEST_U32_HOST));
	TEST_EQ(TEST_U64_HOST, MUL_HTON_U64(TEST_U64_HOST));
#endif

	// Round-trip: hton(ntoh(x)) == x
	TEST_EQ(TEST_U16_HOST, MUL_NTOH_U16(MUL_HTON_U16(TEST_U16_HOST)));
	TEST_EQ(TEST_U32_HOST, MUL_NTOH_U32(MUL_HTON_U32(TEST_U32_HOST)));
	TEST_EQ(TEST_U64_HOST, MUL_NTOH_U64(MUL_HTON_U64(TEST_U64_HOST)));
)

// Test inline functions
TEST_FN(test_functions_runtime,
#if MUL_PLTFM_ARCH_LITTLE_ENDIAN
	// On little-endian, functions should swap bytes
	TEST_EQ(TEST_U16_NET, mul_hton_u16(TEST_U16_HOST));
	TEST_EQ(TEST_U32_NET, mul_hton_u32(TEST_U32_HOST));
	TEST_EQ(TEST_U64_NET, mul_hton_u64(TEST_U64_HOST));

	TEST_EQ(TEST_U16_HOST, mul_ntoh_u16(TEST_U16_NET));
	TEST_EQ(TEST_U32_HOST, mul_ntoh_u32(TEST_U32_NET));
	TEST_EQ(TEST_U64_HOST, mul_ntoh_u64(TEST_U64_NET));
#else
	// On big-endian, functions should be identity
	TEST_EQ(TEST_U16_HOST, mul_hton_u16(TEST_U16_HOST));
	TEST_EQ(TEST_U32_HOST, mul_hton_u32(TEST_U32_HOST));
	TEST_EQ(TEST_U64_HOST, mul_hton_u64(TEST_U64_HOST));
#endif

	// Round-trip
	TEST_EQ(TEST_U16_HOST, mul_ntoh_u16(mul_hton_u16(TEST_U16_HOST)));
	TEST_EQ(TEST_U32_HOST, mul_ntoh_u32(mul_hton_u32(TEST_U32_HOST)));
	TEST_EQ(TEST_U64_HOST, mul_ntoh_u64(mul_hton_u64(TEST_U64_HOST)));
)

// Test that functions match macros
TEST_FN(test_functions_match_macros,
	uint16_t u16Vals[] = { 0, 1, 0x00FF, 0xFF00, 0xFFFF, 0x1234, 0xABCD };
	uint32_t u32Vals[] = { 0, 1, 0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000,
	                       0xFFFFFFFF, 0x12345678, 0xDEADBEEF };
	uint64_t u64Vals[] = { 0, 1, 0x00000000000000FFull, 0xFFFFFFFFFFFFFFFFull,
	                       0x123456789ABCDEF0ull, 0xDEADBEEFCAFEBABEull };

	for (size_t i = 0; i < sizeof(u16Vals) / sizeof(u16Vals[0]); ++i) {
		TEST_EQ(MUL_HTON_U16(u16Vals[i]), mul_hton_u16(u16Vals[i]));
		TEST_EQ(MUL_NTOH_U16(u16Vals[i]), mul_ntoh_u16(u16Vals[i]));
	}

	for (size_t i = 0; i < sizeof(u32Vals) / sizeof(u32Vals[0]); ++i) {
		TEST_EQ(MUL_HTON_U32(u32Vals[i]), mul_hton_u32(u32Vals[i]));
		TEST_EQ(MUL_NTOH_U32(u32Vals[i]), mul_ntoh_u32(u32Vals[i]));
	}

	for (size_t i = 0; i < sizeof(u64Vals) / sizeof(u64Vals[0]); ++i) {
		TEST_EQ(MUL_HTON_U64(u64Vals[i]), mul_hton_u64(u64Vals[i]));
		TEST_EQ(MUL_NTOH_U64(u64Vals[i]), mul_ntoh_u64(u64Vals[i]));
	}
)

// Test that functions can be used as function pointers (C11 extern inline)
TEST_FN(test_function_pointers,
	// Take addresses of functions
	uint16_t (*pfHton16)(uint16_t) = mul_hton_u16;
	uint16_t (*pfNtoh16)(uint16_t) = mul_ntoh_u16;
	uint32_t (*pfHton32)(uint32_t) = mul_hton_u32;
	uint32_t (*pfNtoh32)(uint32_t) = mul_ntoh_u32;
	uint64_t (*pfHton64)(uint64_t) = mul_hton_u64;
	uint64_t (*pfNtoh64)(uint64_t) = mul_ntoh_u64;

	// Call through function pointers
	TEST_EQ(mul_hton_u16(TEST_U16_HOST), pfHton16(TEST_U16_HOST));
	TEST_EQ(mul_ntoh_u16(TEST_U16_NET),  pfNtoh16(TEST_U16_NET));
	TEST_EQ(mul_hton_u32(TEST_U32_HOST), pfHton32(TEST_U32_HOST));
	TEST_EQ(mul_ntoh_u32(TEST_U32_NET),  pfNtoh32(TEST_U32_NET));
	TEST_EQ(mul_hton_u64(TEST_U64_HOST), pfHton64(TEST_U64_HOST));
	TEST_EQ(mul_ntoh_u64(TEST_U64_NET),  pfNtoh64(TEST_U64_NET));

	// Verify function pointers are not NULL
	TEST_TRUE(pfHton16 != NULL);
	TEST_TRUE(pfNtoh16 != NULL);
	TEST_TRUE(pfHton32 != NULL);
	TEST_TRUE(pfNtoh32 != NULL);
	TEST_TRUE(pfHton64 != NULL);
	TEST_TRUE(pfNtoh64 != NULL);
)

// Test edge cases
TEST_FN(test_edge_cases,
	// Zero
	TEST_EQ((uint16_t)0, mul_hton_u16(0));
	TEST_EQ((uint32_t)0, mul_hton_u32(0));
	TEST_EQ((uint64_t)0, mul_hton_u64(0));

	// Max values
	TEST_EQ((uint16_t)0xFFFF, mul_hton_u16(0xFFFF));
	TEST_EQ((uint32_t)0xFFFFFFFF, mul_hton_u32(0xFFFFFFFF));
	TEST_EQ((uint64_t)0xFFFFFFFFFFFFFFFFull, mul_hton_u64(0xFFFFFFFFFFFFFFFFull));

	// Single byte set (test each byte position)
	TEST_EQ(MUL_HTON_U32(0x00000001), mul_hton_u32(0x00000001));
	TEST_EQ(MUL_HTON_U32(0x00000100), mul_hton_u32(0x00000100));
	TEST_EQ(MUL_HTON_U32(0x00010000), mul_hton_u32(0x00010000));
	TEST_EQ(MUL_HTON_U32(0x01000000), mul_hton_u32(0x01000000));
)

// Test byte-level correctness
TEST_FN(test_byte_level,
	// For 32-bit: 0x12345678 in memory on little-endian: 78 56 34 12
	// After hton (to big-endian/network): 12 34 56 78 = 0x78563412 in LE view
	uint32_t host32 = 0x12345678;
	uint32_t net32 = mul_hton_u32(host32);

	unsigned char* pHost = (unsigned char*)&host32;
	unsigned char* pNet = (unsigned char*)&net32;

#if MUL_PLTFM_ARCH_LITTLE_ENDIAN
	// On little-endian, network byte order should have MSB first
	TEST_EQ(pHost[0], pNet[3]);
	TEST_EQ(pHost[1], pNet[2]);
	TEST_EQ(pHost[2], pNet[1]);
	TEST_EQ(pHost[3], pNet[0]);
#else
	// On big-endian, no change expected
	TEST_EQ(pHost[0], pNet[0]);
	TEST_EQ(pHost[1], pNet[1]);
	TEST_EQ(pHost[2], pNet[2]);
	TEST_EQ(pHost[3], pNet[3]);
#endif
)

KU_MAIN({
	RUN_TEST(test_macros_compile_time, eMulUtContinueOnFail);
	RUN_TEST(test_functions_runtime, eMulUtContinueOnFail);
	RUN_TEST(test_functions_match_macros, eMulUtContinueOnFail);
	RUN_TEST(test_function_pointers, eMulUtContinueOnFail);
	RUN_TEST(test_edge_cases, eMulUtContinueOnFail);
	RUN_TEST(test_byte_level, eMulUtContinueOnFail);

	TEST_DONE();
})
