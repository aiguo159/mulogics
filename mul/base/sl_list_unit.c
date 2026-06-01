/*
*/

#include "mul/base/ku_main.h"
#include "mul/base/printf_fn.h"
#include "mul/base/simp_unit.h"
#include "mul/base/sl_list.h"
#include "mul/base/xio.h"

typedef struct _lnkInt {
	slListHead_t list;
	int d;
} ptrInt_t;

#define LNKINT_PRINT(p) \
if (p) { MUL_PRINTF( \
		"%d, %p\n", ((ptrInt_t*)p)->d, ((ptrInt_t*)p)->list.pNext); }  \
else { MUL_PRINTF("(nil)\n"); }

static void print_list(const void *p)
{
	const ptrInt_t *pe = (const ptrInt_t*)p;
	MUL_PRINTF("%p: %d, %p\n", pe, pe->d, pe->list.pNext);
}

static bool lnkint_match_98(const void* px)
{
	const ptrInt_t* pe = (const ptrInt_t*)px;
	return (pe->d == 98);
}

static bool lnkint_match_p(const int *p0, const ptrInt_t *pd)
{
	return (*p0 == pd->d);
}

static bool lnkint_match_x(int nx, const void* px)
{
	const ptrInt_t *pe = (const ptrInt_t*)px;
	return (nx == pe->d);
}

static bool lnkint_elm_le(const void *pNew, const void *pX)
{
	return (((const ptrInt_t *)pX)->d >= ((const ptrInt_t *)pNew)->d);
}

TEST_PREPARE(false);

#define MATCH_WITH_VAL(val, pe) (((ptrInt_t*)(pe))->d == (val))
#define MATCH_101(pe) (((ptrInt_t*)(pe))->d == 101)

TEST_FN(test_singly_list,
{
	DECL_SL_LIST_HEAD(listHead);
	SL_LIST_FOR_EACH_DO(listHead.pNext, print_list);
	SL_LIST_FOR_EACH(listHead.pNext, px) { print_list(px); }

	ptrInt_t e1 = { {0}, 92 };
	sl_list_insert_head(&listHead, &e1.list);
	MUL_PRINTF("after 92 inserted:\n");
	SL_LIST_FOR_EACH_DO(listHead.pNext, print_list);
	ptrInt_t e2 = { {0}, 101 };
	sl_list_insert_head(&listHead, &e2.list);

	ptrInt_t e3 = { {0}, 98 };
	sl_list_insert_head(&listHead, &e3.list);

	ptrInt_t e4 = { {0}, 82 };
	sl_list_insert_head(&listHead, &e4.list);

	MUL_PRINTF("after all inserted:\n");
	SL_LIST_FOR_EACH_DO(listHead.pNext, print_list);

	const void *expected[] = { &e4, &e3, &e2, &e1 };
	int i = 0;
	SL_LIST_FOR_EACH(listHead.pNext, pElm) {
		TEST_EQ(expected[i], pElm);
		++i;
	}

	MUL_PRINTF("via FOR_EACH\n");
	SL_LIST_FOR_EACH(listHead.pNext, px) { LNKINT_PRINT(px); }

	slListHead_t *pElmFound;
	SL_LIST_SEARCH(listHead.pNext, lnkint_match_98, pElmFound);
	DBG_ONLY(LNKINT_PRINT(pElmFound));
	TEST_TRUE(pElmFound != NULL);
	TEST_EQ(98, ((ptrInt_t*)pElmFound)->d);

	pElmFound = sl_list_find(listHead.pNext, lnkint_match_98);
	TEST_TRUE(pElmFound != NULL);
	TEST_EQ(98, ((ptrInt_t*)pElmFound)->d);

	SL_LIST_SEARCH_P(listHead.pNext, MATCH_WITH_VAL, 82, pElmFound);
	TEST_TRUE(pElmFound != NULL);
	TEST_EQ(82, ((ptrInt_t*)pElmFound)->d);

	SL_LIST_SEARCH_P(listHead.pNext, lnkint_match_x, 101, pElmFound);
	TEST_TRUE(pElmFound != NULL);
	TEST_EQ(101, ((ptrInt_t*)pElmFound)->d);

	int nToMatch = 92;
	pElmFound = sl_list_find_p(listHead.pNext,
			(mulP2PredicateFn_t*)lnkint_match_p, &nToMatch);
	TEST_TRUE(pElmFound != NULL);
	TEST_EQ(nToMatch, ((ptrInt_t*)pElmFound)->d);

	GCC_ONLY({
		TEST_PTR_EQ(&e3, SL_LIST_FIND(listHead.pNext, lnkint_match_98));
		TEST_PTR_EQ(&e3, SL_LIST_FIND_P(listHead.pNext, lnkint_match_x, e3.d));
		TEST_PTR_EQ(&e1, SL_LIST_FIND_P(listHead.pNext, lnkint_match_x, e1.d));
		TEST_PTR_EQ(&e4, SL_LIST_FIND_P(listHead.pNext, lnkint_match_x, e4.d));
		TEST_PTR_EQ(&e2, SL_LIST_FIND(listHead.pNext, MATCH_101));
	})

	TEST_EQ(NULL, sl_list_rmv_next(pElmFound));
	TEST_PTR_EQ(&e2, sl_list_rmv_next(&e3.list));

	SL_LIST_SEARCH_P(listHead.pNext, lnkint_match_x, e2.d, pElmFound);
	TEST_EQ(NULL, pElmFound);
	SL_LIST_SEARCH_P(listHead.pNext, lnkint_match_x, e3.d, pElmFound);
	TEST_PTR_EQ(&e3, pElmFound);
	SL_LIST_SEARCH_P(listHead.pNext, lnkint_match_x, e1.d, pElmFound);
	TEST_PTR_EQ(&e1, pElmFound);

	sl_list_insert_tail(listHead.pNext, &e2.list);
	SL_LIST_FOR_EACH_DO(listHead.pNext, print_list);
	TEST_PTR_EQ(&e2, e1.list.pNext);

	TEST_PTR_EQ(&e1, sl_list_rmv_all_after(&e3.list));
	TEST_EQ(NULL, e3.list.pNext);

	SL_LIST_SEARCH_P(listHead.pNext, MATCH_WITH_VAL, 101, pElmFound);
	TEST_EQ(NULL, pElmFound);
	SL_LIST_SEARCH_P(listHead.pNext, MATCH_WITH_VAL, 92, pElmFound);
	TEST_EQ(NULL, pElmFound);
});

#ifdef __GNUC__

TEST_FN(test_singly_list_gcc,
{
	DECL_SL_LIST_HEAD(listHead);

	ptrInt_t e1 = { {0}, 92 };
	sl_list_insert_head(&listHead, &e1.list);
	ptrInt_t e2 = { {0}, 101 };
	sl_list_insert_head(&listHead, &e2.list);
	ptrInt_t e3 = { {0}, 98 };
	sl_list_insert_head(&listHead, &e3.list);
	ptrInt_t e4 = { {0}, 82 };
	sl_list_insert_head(&listHead, &e4.list);

	TEST_PTR_EQ(&e3, SL_LIST_FIND(listHead.pNext, lnkint_match_98));
	TEST_PTR_EQ(&e3, SL_LIST_FIND_P(listHead.pNext, lnkint_match_x, e3.d));
	TEST_PTR_EQ(&e1, SL_LIST_FIND_P(listHead.pNext, lnkint_match_x, e1.d));
	TEST_PTR_EQ(&e4, SL_LIST_FIND_P(listHead.pNext, lnkint_match_x, e4.d));
#define MATCH_101(pe) (((ptrInt_t*)(pe))->d == 101)
	TEST_PTR_EQ(&e2, SL_LIST_FIND(listHead.pNext, MATCH_101));
});

#endif

TEST_FN(test_ordered_list,
{
	DECL_SL_LIST_HEAD(listHead);
	ptrInt_t elms[] = {
		{ {0}, 92 },
		{ {0}, 101 },
		{ {0}, 98 },
		{ {0}, 82 }
	};

	for (int i = 0; i < (int)(sizeof(elms) / sizeof(ptrInt_t)); ++i) {
		sl_list_ordered_insert(&listHead, &elms[i].list, lnkint_elm_le);
	}
	TEST_PTR_EQ(&elms[3].list, listHead.pNext);
	TEST_PTR_EQ(&elms[0].list, elms[3].list.pNext);
	TEST_PTR_EQ(&elms[2].list, elms[0].list.pNext);
	TEST_PTR_EQ(&elms[1].list, elms[2].list.pNext);
	TEST_PTR_EQ(NULL, elms[1].list.pNext);
});

TEST_FN(test_ordered_list_macro,
{
	DECL_SL_LIST_HEAD(listHead);
	ptrInt_t elms[] = {
		{ {0}, 92 },
		{ {0}, 101 },
		{ {0}, 98 },
		{ {0}, 82 }
	};

	for (int i = 0; i < (int)(sizeof(elms) / sizeof(ptrInt_t)); ++i) {
		SL_LIST_ORDERED_INSERT(&listHead, &elms[i].list, lnkint_elm_le);
	}
	TEST_PTR_EQ(&elms[3].list, listHead.pNext);
	TEST_PTR_EQ(&elms[0].list, elms[3].list.pNext);
	TEST_PTR_EQ(&elms[2].list, elms[0].list.pNext);
	TEST_PTR_EQ(&elms[1].list, elms[2].list.pNext);
	TEST_PTR_EQ(NULL, elms[1].list.pNext);
});


KU_MAIN({
	RUN_TEST(test_singly_list, false);

	RUN_TEST(test_ordered_list, false);
	RUN_TEST(test_ordered_list_macro, false);

	GCC_ONLY(RUN_TEST(test_singly_list_gcc, false));

	TEST_DONE();
})
