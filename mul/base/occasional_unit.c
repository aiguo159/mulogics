#include "mul/base/occasional.h"

#include <pthread.h>

#include "mul/base/unit.h"
#include "mul/base/xp/atomic.h"

TEST_FN(occasional, basic, eMulUtContinueOnFail, {
	int i;
	int n1 = 101;
	for (i = 0; i < 20; ++i) {
		MUL_DO_ONCE(++n1);
	}
	TEST_EQ(102, n1);

	for (i = 0; i < 20; ++i) {
		MUL_DO_EVERY_N(5, ++n1);
	}
	TEST_EQ(106, n1);

	for (i = 0; i < 20; ++i) {
		MUL_DO_FIRST_N(3, ++n1);
	}
	TEST_EQ(109, n1);

	for (i = 0; i < 15; ++i) {
		MUL_DO_AFTER_N(10, ++n1);
	}
	TEST_EQ(114, n1);
})

#define NUM_THREADS 8
#define ITERATIONS 10000

static atomic_int_t g_once = ATOMIC_INT_INIT(0);
static atomic_int_t g_every = ATOMIC_INT_INIT(0);
static atomic_int_t g_every2 = ATOMIC_INT_INIT(0);
static atomic_int_t g_first = ATOMIC_INT_INIT(0);
static atomic_int_t g_after = ATOMIC_INT_INIT(0);

static void* test_thread_func(void* arg)
{
	(void)arg;
	for (int i = 0; i < ITERATIONS; ++i) {
		MUL_DO_ONCE(atomic_fetch_add_(&g_once, 1));
		MUL_DO_EVERY_N(5, atomic_fetch_add_(&g_every, 1));
		MUL_DO_EVERY_N2(8, atomic_fetch_add_(&g_every2, 1));
		MUL_DO_FIRST_N(3, atomic_fetch_add_(&g_first, 1));
		MUL_DO_AFTER_N(10, atomic_fetch_add_(&g_after, 1));
	}
	return NULL;
}

TEST_FN(occasional, multithread, eMulUtContinueOnFail, {
	pthread_t threads[NUM_THREADS];

	// Spawn threads
	for (int i = 0; i < NUM_THREADS; ++i) {
		pthread_create(&threads[i], NULL, test_thread_func, NULL);
	}

	// Wait for completion
	for (int i = 0; i < NUM_THREADS; ++i) {
		pthread_join(threads[i], NULL);
	}

	int total_hits = NUM_THREADS * ITERATIONS;

	// Verify exact mathematics on wait-free concurrency blocks!
	TEST_EQ(1, atomic_load(&g_once));
	TEST_EQ(total_hits / 5, atomic_load(&g_every));
	TEST_EQ(total_hits / 8, atomic_load(&g_every2));
	TEST_EQ(3, atomic_load(&g_first));
	TEST_EQ(total_hits - 10, atomic_load(&g_after));
})

TEST_FN(occasional, single_thread, eMulUtContinueOnFail, {
	int i;
	int n1 = 101;
	for (i = 0; i < 20; ++i) {
		MUL_DO_ONCE_ST(++n1);
	}
	TEST_EQ(102, n1);

	for (i = 0; i < 20; ++i) {
		MUL_DO_EVERY_N_ST(5, ++n1);
	}
	TEST_EQ(106, n1);

	for (i = 0; i < 20; ++i) {
		MUL_DO_EVERY_N2_ST(8, ++n1);
	}
	TEST_EQ(108, n1);

	for (i = 0; i < 20; ++i) {
		MUL_DO_FIRST_N_ST(3, ++n1);
	}
	TEST_EQ(111, n1);

	for (i = 0; i < 15; ++i) {
		MUL_DO_AFTER_N_ST(10, ++n1);
	}
	TEST_EQ(116, n1);
})
