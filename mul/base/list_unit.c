/*
@file list_unit.c

Unit tests for doubly-linked list (list.h).
*/

#include "mul/base/ku_main.h"
#include "mul/base/printf_fn.h"
#include "mul/base/simp_unit.h"
#include "mul/base/list.h"
#include "mul/base/xio.h"

typedef struct _lnkInt {
	listHead_t list;
	int d;
} lnkInt_t;

#define LNKINT_PRINT(p) \
if (p) { MUL_PRINTF( \
		"%d, prev=%p, next=%p\n", ((lnkInt_t*)p)->d,  \
		((lnkInt_t*)p)->list.pPrev, ((lnkInt_t*)p)->list.pNext); }  \
else { MUL_PRINTF("(nil)\n"); }

static void print_list_elm(const void *p)
{
	const lnkInt_t *pe = (const lnkInt_t*)p;
	MUL_PRINTF("%p: %d, prev=%p, next=%p\n",
			pe, pe->d, pe->list.pPrev, pe->list.pNext);
}

static bool lnkint_match_98(const void* px)
{
	const lnkInt_t* pe = (const lnkInt_t*)px;
	return (pe->d == 98);
}

static bool lnkint_match_p(const int *p0, const lnkInt_t *pd)
{
	return (*p0 == pd->d);
}

static bool lnkint_match_x(int nx, const void* px)
{
	const lnkInt_t *pe = (const lnkInt_t*)px;
	return (nx == pe->d);
}

static bool lnkint_elm_le(const void *pNew, const void *pX)
{
	return (((const lnkInt_t *)pX)->d >= ((const lnkInt_t *)pNew)->d);
}

TEST_PREPARE(false);

#define MATCH_WITH_VAL(val, pe) (((lnkInt_t*)(pe))->d == (val))
#define MATCH_101(pe) (((lnkInt_t*)(pe))->d == 101)

TEST_FN(test_list_init,
{
	DECL_LIST_HEAD(listHead);

	// Test empty list
	TEST_TRUE(list_empty(&listHead));
	TEST_EQ(&listHead, listHead.pNext);
	TEST_EQ(&listHead, listHead.pPrev);
	TEST_EQ(0, list_count(&listHead));
	TEST_EQ(NULL, list_first(&listHead));
	TEST_EQ(NULL, list_last(&listHead));

	// Test list_init_head
	listHead_t head2;
	list_init_head(&head2);
	TEST_TRUE(list_empty(&head2));
	TEST_EQ(&head2, head2.pNext);
	TEST_EQ(&head2, head2.pPrev);
});

TEST_FN(test_list_insert,
{
	DECL_LIST_HEAD(listHead);

	lnkInt_t e1 = { {0, 0}, 92 };
	lnkInt_t e2 = { {0, 0}, 101 };
	lnkInt_t e3 = { {0, 0}, 98 };
	lnkInt_t e4 = { {0, 0}, 82 };

	// Insert at head (LIFO order: e4, e3, e2, e1)
	list_insert_head(&listHead, &e1.list);
	TEST_TRUE(!list_empty(&listHead));
	TEST_TRUE(list_is_singular(&listHead));
	TEST_EQ(1, list_count(&listHead));
	TEST_PTR_EQ(&e1.list, list_first(&listHead));
	TEST_PTR_EQ(&e1.list, list_last(&listHead));

	list_insert_head(&listHead, &e2.list);
	TEST_TRUE(!list_is_singular(&listHead));
	TEST_EQ(2, list_count(&listHead));
	TEST_PTR_EQ(&e2.list, list_first(&listHead));
	TEST_PTR_EQ(&e1.list, list_last(&listHead));

	list_insert_head(&listHead, &e3.list);
	list_insert_head(&listHead, &e4.list);
	TEST_EQ(4, list_count(&listHead));

	// Verify order: e4 -> e3 -> e2 -> e1
	TEST_PTR_EQ(&e4.list, listHead.pNext);
	TEST_PTR_EQ(&e3.list, e4.list.pNext);
	TEST_PTR_EQ(&e2.list, e3.list.pNext);
	TEST_PTR_EQ(&e1.list, e2.list.pNext);
	TEST_PTR_EQ(&listHead, e1.list.pNext);

	// Verify backward links
	TEST_PTR_EQ(&e1.list, listHead.pPrev);
	TEST_PTR_EQ(&e2.list, e1.list.pPrev);
	TEST_PTR_EQ(&e3.list, e2.list.pPrev);
	TEST_PTR_EQ(&e4.list, e3.list.pPrev);
	TEST_PTR_EQ(&listHead, e4.list.pPrev);

	MUL_PRINTF("List after head insertions:\n");
	LIST_FOR_EACH_DO(&listHead, print_list_elm);
});

TEST_FN(test_list_insert_tail,
{
	DECL_LIST_HEAD(listHead);

	lnkInt_t e1 = { {0, 0}, 92 };
	lnkInt_t e2 = { {0, 0}, 101 };
	lnkInt_t e3 = { {0, 0}, 98 };
	lnkInt_t e4 = { {0, 0}, 82 };

	// Insert at tail (FIFO order: e1, e2, e3, e4)
	list_insert_tail(&listHead, &e1.list);
	list_insert_tail(&listHead, &e2.list);
	list_insert_tail(&listHead, &e3.list);
	list_insert_tail(&listHead, &e4.list);
	TEST_EQ(4, list_count(&listHead));

	// Verify order: e1 -> e2 -> e3 -> e4
	TEST_PTR_EQ(&e1.list, listHead.pNext);
	TEST_PTR_EQ(&e2.list, e1.list.pNext);
	TEST_PTR_EQ(&e3.list, e2.list.pNext);
	TEST_PTR_EQ(&e4.list, e3.list.pNext);
	TEST_PTR_EQ(&listHead, e4.list.pNext);

	TEST_PTR_EQ(&e1.list, list_first(&listHead));
	TEST_PTR_EQ(&e4.list, list_last(&listHead));

	MUL_PRINTF("List after tail insertions:\n");
	LIST_FOR_EACH_DO(&listHead, print_list_elm);
});

TEST_FN(test_list_remove,
{
	DECL_LIST_HEAD(listHead);

	lnkInt_t e1 = { {0, 0}, 92 };
	lnkInt_t e2 = { {0, 0}, 101 };
	lnkInt_t e3 = { {0, 0}, 98 };

	list_insert_tail(&listHead, &e1.list);
	list_insert_tail(&listHead, &e2.list);
	list_insert_tail(&listHead, &e3.list);

	// Remove middle element
	list_remove(&e2.list);
	TEST_EQ(2, list_count(&listHead));
	TEST_EQ(NULL, e2.list.pNext);
	TEST_EQ(NULL, e2.list.pPrev);
	TEST_PTR_EQ(&e3.list, e1.list.pNext);
	TEST_PTR_EQ(&e1.list, e3.list.pPrev);

	// Remove first element
	list_remove(&e1.list);
	TEST_EQ(1, list_count(&listHead));
	TEST_PTR_EQ(&e3.list, listHead.pNext);
	TEST_PTR_EQ(&listHead, e3.list.pPrev);

	// Remove last element
	list_remove(&e3.list);
	TEST_TRUE(list_empty(&listHead));
});

TEST_FN(test_list_pop,
{
	DECL_LIST_HEAD(listHead);

	lnkInt_t e1 = { {0, 0}, 92 };
	lnkInt_t e2 = { {0, 0}, 101 };
	lnkInt_t e3 = { {0, 0}, 98 };

	// Test pop on empty list
	TEST_EQ(NULL, list_pop_front(&listHead));
	TEST_EQ(NULL, list_pop_back(&listHead));

	list_insert_tail(&listHead, &e1.list);
	list_insert_tail(&listHead, &e2.list);
	list_insert_tail(&listHead, &e3.list);

	// Pop front (should be e1)
	listHead_t *pPopped = list_pop_front(&listHead);
	TEST_PTR_EQ(&e1.list, pPopped);
	TEST_EQ(2, list_count(&listHead));
	TEST_PTR_EQ(&e2.list, list_first(&listHead));

	// Pop back (should be e3)
	pPopped = list_pop_back(&listHead);
	TEST_PTR_EQ(&e3.list, pPopped);
	TEST_EQ(1, list_count(&listHead));
	TEST_PTR_EQ(&e2.list, list_first(&listHead));
	TEST_PTR_EQ(&e2.list, list_last(&listHead));

	// Pop last element
	pPopped = list_pop_front(&listHead);
	TEST_PTR_EQ(&e2.list, pPopped);
	TEST_TRUE(list_empty(&listHead));
});

TEST_FN(test_list_replace,
{
	DECL_LIST_HEAD(listHead);

	lnkInt_t e1 = { {0, 0}, 92 };
	lnkInt_t e2 = { {0, 0}, 101 };
	lnkInt_t e3 = { {0, 0}, 98 };
	lnkInt_t e4 = { {0, 0}, 82 };

	list_insert_tail(&listHead, &e1.list);
	list_insert_tail(&listHead, &e2.list);
	list_insert_tail(&listHead, &e3.list);

	// Replace e2 with e4
	list_replace(&e2.list, &e4.list);
	TEST_EQ(3, list_count(&listHead));
	TEST_EQ(NULL, e2.list.pNext);
	TEST_EQ(NULL, e2.list.pPrev);

	// Verify order: e1 -> e4 -> e3
	TEST_PTR_EQ(&e1.list, listHead.pNext);
	TEST_PTR_EQ(&e4.list, e1.list.pNext);
	TEST_PTR_EQ(&e3.list, e4.list.pNext);
});

TEST_FN(test_list_move,
{
	DECL_LIST_HEAD(list1);
	DECL_LIST_HEAD(list2);

	lnkInt_t e1 = { {0, 0}, 92 };
	lnkInt_t e2 = { {0, 0}, 101 };
	lnkInt_t e3 = { {0, 0}, 98 };

	list_insert_tail(&list1, &e1.list);
	list_insert_tail(&list1, &e2.list);
	list_insert_tail(&list1, &e3.list);

	// Move e2 to head of list2
	list_move_to_head(&list2, &e2.list);
	TEST_EQ(2, list_count(&list1));
	TEST_EQ(1, list_count(&list2));
	TEST_PTR_EQ(&e2.list, list_first(&list2));

	// Move e3 to tail of list2
	list_move_to_tail(&list2, &e3.list);
	TEST_EQ(1, list_count(&list1));
	TEST_EQ(2, list_count(&list2));
	TEST_PTR_EQ(&e3.list, list_last(&list2));
});

TEST_FN(test_list_splice,
{
	DECL_LIST_HEAD(list1);
	DECL_LIST_HEAD(list2);

	lnkInt_t e1 = { {0, 0}, 1 };
	lnkInt_t e2 = { {0, 0}, 2 };
	lnkInt_t e3 = { {0, 0}, 3 };
	lnkInt_t e4 = { {0, 0}, 4 };

	list_insert_tail(&list1, &e1.list);
	list_insert_tail(&list1, &e2.list);
	list_insert_tail(&list2, &e3.list);
	list_insert_tail(&list2, &e4.list);

	// Splice list2 to head of list1
	list_splice_head(&list1, &list2);
	TEST_EQ(4, list_count(&list1));
	TEST_TRUE(list_empty(&list2));

	// Verify order: e3 -> e4 -> e1 -> e2
	TEST_PTR_EQ(&e3.list, list_first(&list1));
	TEST_PTR_EQ(&e4.list, e3.list.pNext);
	TEST_PTR_EQ(&e1.list, e4.list.pNext);
	TEST_PTR_EQ(&e2.list, e1.list.pNext);
});

TEST_FN(test_list_splice_tail,
{
	DECL_LIST_HEAD(list1);
	DECL_LIST_HEAD(list2);

	lnkInt_t e1 = { {0, 0}, 1 };
	lnkInt_t e2 = { {0, 0}, 2 };
	lnkInt_t e3 = { {0, 0}, 3 };
	lnkInt_t e4 = { {0, 0}, 4 };

	list_insert_tail(&list1, &e1.list);
	list_insert_tail(&list1, &e2.list);
	list_insert_tail(&list2, &e3.list);
	list_insert_tail(&list2, &e4.list);

	// Splice list2 to tail of list1
	list_splice_tail(&list1, &list2);
	TEST_EQ(4, list_count(&list1));
	TEST_TRUE(list_empty(&list2));

	// Verify order: e1 -> e2 -> e3 -> e4
	TEST_PTR_EQ(&e1.list, list_first(&list1));
	TEST_PTR_EQ(&e2.list, e1.list.pNext);
	TEST_PTR_EQ(&e3.list, e2.list.pNext);
	TEST_PTR_EQ(&e4.list, e3.list.pNext);
});

TEST_FN(test_list_iteration,
{
	DECL_LIST_HEAD(listHead);

	lnkInt_t e1 = { {0, 0}, 1 };
	lnkInt_t e2 = { {0, 0}, 2 };
	lnkInt_t e3 = { {0, 0}, 3 };
	lnkInt_t e4 = { {0, 0}, 4 };

	list_insert_tail(&listHead, &e1.list);
	list_insert_tail(&listHead, &e2.list);
	list_insert_tail(&listHead, &e3.list);
	list_insert_tail(&listHead, &e4.list);

	// Forward iteration
	const void *expected[] = { &e1, &e2, &e3, &e4 };
	int i = 0;
	LIST_FOR_EACH(&listHead, pElm) {
		TEST_PTR_EQ(expected[i], pElm);
		++i;
	}
	TEST_EQ(4, i);

	// Reverse iteration
	const void *expected_rev[] = { &e4, &e3, &e2, &e1 };
	i = 0;
	LIST_FOR_EACH_REVERSE(&listHead, pElm) {
		TEST_PTR_EQ(expected_rev[i], pElm);
		++i;
	}
	TEST_EQ(4, i);
});

TEST_FN(test_list_safe_iteration,
{
	DECL_LIST_HEAD(listHead);

	lnkInt_t e1 = { {0, 0}, 1 };
	lnkInt_t e2 = { {0, 0}, 2 };
	lnkInt_t e3 = { {0, 0}, 3 };
	lnkInt_t e4 = { {0, 0}, 4 };

	list_insert_tail(&listHead, &e1.list);
	list_insert_tail(&listHead, &e2.list);
	list_insert_tail(&listHead, &e3.list);
	list_insert_tail(&listHead, &e4.list);

	// Remove even-numbered elements during iteration
	LIST_FOR_EACH_SAFE(&listHead, pElm) {
		lnkInt_t *pe = (lnkInt_t*)pElm;
		if (pe->d % 2 == 0) {
			list_remove(pElm);
		}
	}
	TEST_EQ(2, list_count(&listHead));

	// Verify remaining: e1 -> e3
	TEST_PTR_EQ(&e1.list, list_first(&listHead));
	TEST_PTR_EQ(&e3.list, list_last(&listHead));
});

TEST_FN(test_list_search,
{
	DECL_LIST_HEAD(listHead);

	lnkInt_t e1 = { {0, 0}, 92 };
	lnkInt_t e2 = { {0, 0}, 101 };
	lnkInt_t e3 = { {0, 0}, 98 };
	lnkInt_t e4 = { {0, 0}, 82 };

	list_insert_tail(&listHead, &e1.list);
	list_insert_tail(&listHead, &e2.list);
	list_insert_tail(&listHead, &e3.list);
	list_insert_tail(&listHead, &e4.list);

	// Search using macro
	listHead_t *pElmFound;
	LIST_SEARCH(&listHead, lnkint_match_98, pElmFound);
	TEST_PTR_EQ(&e3.list, pElmFound);
	TEST_EQ(98, ((lnkInt_t*)pElmFound)->d);

	// Search using function
	pElmFound = list_find(&listHead, lnkint_match_98);
	TEST_PTR_EQ(&e3.list, pElmFound);

	// Search with parameter
	LIST_SEARCH_P(&listHead, MATCH_WITH_VAL, 82, pElmFound);
	TEST_PTR_EQ(&e4.list, pElmFound);

	LIST_SEARCH_P(&listHead, lnkint_match_x, 101, pElmFound);
	TEST_PTR_EQ(&e2.list, pElmFound);

	int nToMatch = 92;
	pElmFound = list_find_p(&listHead,
			(mulP2PredicateFn_t*)lnkint_match_p, &nToMatch);
	TEST_PTR_EQ(&e1.list, pElmFound);

	// Search for non-existent value
	LIST_SEARCH_P(&listHead, lnkint_match_x, 999, pElmFound);
	TEST_EQ(NULL, pElmFound);
});

#ifdef __GNUC__

TEST_FN(test_list_find_gcc,
{
	DECL_LIST_HEAD(listHead);

	lnkInt_t e1 = { {0, 0}, 92 };
	lnkInt_t e2 = { {0, 0}, 101 };
	lnkInt_t e3 = { {0, 0}, 98 };
	lnkInt_t e4 = { {0, 0}, 82 };

	list_insert_tail(&listHead, &e1.list);
	list_insert_tail(&listHead, &e2.list);
	list_insert_tail(&listHead, &e3.list);
	list_insert_tail(&listHead, &e4.list);

	TEST_PTR_EQ(&e3.list, LIST_FIND(&listHead, lnkint_match_98));
	TEST_PTR_EQ(&e3.list, LIST_FIND_P(&listHead, lnkint_match_x, e3.d));
	TEST_PTR_EQ(&e1.list, LIST_FIND_P(&listHead, lnkint_match_x, e1.d));
	TEST_PTR_EQ(&e4.list, LIST_FIND_P(&listHead, lnkint_match_x, e4.d));
	TEST_PTR_EQ(&e2.list, LIST_FIND(&listHead, MATCH_101));
	TEST_EQ(NULL, LIST_FIND_P(&listHead, lnkint_match_x, 999));
});

#endif

TEST_FN(test_ordered_list,
{
	DECL_LIST_HEAD(listHead);
	lnkInt_t elms[] = {
		{ {0, 0}, 92 },
		{ {0, 0}, 101 },
		{ {0, 0}, 98 },
		{ {0, 0}, 82 }
	};

	for (int i = 0; i < (int)(sizeof(elms) / sizeof(lnkInt_t)); ++i) {
		list_ordered_insert(&listHead, &elms[i].list, lnkint_elm_le);
	}

	// Verify sorted order: 82 -> 92 -> 98 -> 101
	TEST_PTR_EQ(&elms[3].list, list_first(&listHead));  // 82
	TEST_PTR_EQ(&elms[0].list, elms[3].list.pNext);     // 92
	TEST_PTR_EQ(&elms[2].list, elms[0].list.pNext);     // 98
	TEST_PTR_EQ(&elms[1].list, elms[2].list.pNext);     // 101
	TEST_PTR_EQ(&listHead, elms[1].list.pNext);

	MUL_PRINTF("Ordered list:\n");
	LIST_FOR_EACH_DO(&listHead, print_list_elm);
});


KU_MAIN({
	RUN_TEST(test_list_init, false);
	RUN_TEST(test_list_insert, false);
	RUN_TEST(test_list_insert_tail, false);
	RUN_TEST(test_list_remove, false);
	RUN_TEST(test_list_pop, false);
	RUN_TEST(test_list_replace, false);
	RUN_TEST(test_list_move, false);
	RUN_TEST(test_list_splice, false);
	RUN_TEST(test_list_splice_tail, false);
	RUN_TEST(test_list_iteration, false);
	RUN_TEST(test_list_safe_iteration, false);
	RUN_TEST(test_list_search, false);
	RUN_TEST(test_ordered_list, false);

	GCC_ONLY(RUN_TEST(test_list_find_gcc, false));

	TEST_DONE();
})
