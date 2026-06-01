/**
@file list.h

@brief Doubly-Linked List.

@ingroup mulBase

This is a circular doubly-linked list implementation similar to the Linux
kernel's list.h. The list head serves as a sentinel node - an empty list
has both prev and next pointing to itself.
*/

#ifndef MUL_BASE_LIST_H_
#define MUL_BASE_LIST_H_

#include "mul/base/defs.h"
#include "mul/base/fn_types.h"
#include "mul/base/passert.h"

#ifdef __cplusplus
extern "C" {
#endif

/// List head to be embedded in struct which will be list elements.
/// For a circular doubly-linked list, an empty list has both pPrev and pNext
/// pointing to the head itself.
typedef struct listHead {
	struct listHead *pPrev;
	struct listHead *pNext;
} listHead_t;

#define LIST_HEAD_INITIALIZER(name) { &(name), &(name) }

#define DECL_LIST_HEAD(name)  \
listHead_t name = LIST_HEAD_INITIALIZER(name)

/// Initializes list head to empty (circular, pointing to itself).
static inline void list_init_head(listHead_t *head)
{
	head->pPrev = head;
	head->pNext = head;
}

/// Returns true if list is empty.
static inline bool list_empty(const listHead_t *head)
{
	return head->pNext == head;
}

/// Returns true if this is the only element in the list (besides the head).
static inline bool list_is_singular(const listHead_t *head)
{
	return !list_empty(head) && (head->pNext == head->pPrev);
}

/// Internal: inserts pNewElm between pPrev and pNext.
static inline void _list_insert_between(
		listHead_t *pPrev, listHead_t *pNext, listHead_t *pNewElm)
{
	pNewElm->pPrev = pPrev;
	pNewElm->pNext = pNext;
	pPrev->pNext = pNewElm;
	pNext->pPrev = pNewElm;
}

/// Inserts new element pNewElm after existing element pCurElm.
static inline void list_insert_after(
		listHead_t *pCurElm, listHead_t *pNewElm)
{
	MUL_DASSERT((pCurElm != NULL) && (pNewElm != NULL));
	_list_insert_between(pCurElm, pCurElm->pNext, pNewElm);
}

/// Inserts new element pNewElm before existing element pCurElm.
static inline void list_insert_before(
		listHead_t *pCurElm, listHead_t *pNewElm)
{
	MUL_DASSERT((pCurElm != NULL) && (pNewElm != NULL));
	_list_insert_between(pCurElm->pPrev, pCurElm, pNewElm);
}

/// Inserts new element at the head of the list (after pListHead).
/// For a stack-like (LIFO) behavior.
static inline void list_insert_head(
		listHead_t *pListHead, listHead_t *pNewElm)
{
	list_insert_after(pListHead, pNewElm);
}

/// Inserts new element at the tail of the list (before pListHead).
/// For a queue-like (FIFO) behavior. O(1) operation.
static inline void list_insert_tail(
		listHead_t *pListHead, listHead_t *pNewElm)
{
	list_insert_before(pListHead, pNewElm);
}

/// Same as @ref list_insert_tail().
static inline void list_append(
		listHead_t *pListHead, listHead_t *pNewElm)
{
	list_insert_tail(pListHead, pNewElm);
}

/// Internal: removes element by connecting its prev and next neighbors.
static inline void _list_remove_entry(listHead_t *pPrev, listHead_t *pNext)
{
	pPrev->pNext = pNext;
	pNext->pPrev = pPrev;
}

/// Removes element pElm from the list.
/// After removal, pElm's pointers are set to NULL for safety.
static inline void list_remove(listHead_t *pElm)
{
	MUL_DASSERT(pElm != NULL);
	_list_remove_entry(pElm->pPrev, pElm->pNext);
	pElm->pPrev = NULL;
	pElm->pNext = NULL;
}

/// Removes element pElm from the list and reinitializes it.
/// After removal, pElm points to itself (empty list state).
static inline void list_remove_init(listHead_t *pElm)
{
	MUL_DASSERT(pElm != NULL);
	_list_remove_entry(pElm->pPrev, pElm->pNext);
	list_init_head(pElm);
}

/// Removes and returns the first element (after head) from the list.
/// @return the removed element, or NULL if list is empty.
static inline listHead_t *list_pop_front(listHead_t *pListHead)
{
	if (list_empty(pListHead)) {
		return NULL;
	}
	listHead_t *pFirst = pListHead->pNext;
	list_remove(pFirst);
	return pFirst;
}

/// Removes and returns the last element (before head) from the list.
/// @return the removed element, or NULL if list is empty.
static inline listHead_t *list_pop_back(listHead_t *pListHead)
{
	if (list_empty(pListHead)) {
		return NULL;
	}
	listHead_t *pLast = pListHead->pPrev;
	list_remove(pLast);
	return pLast;
}

/// Returns the first element (after head), or NULL if empty.
static inline listHead_t *list_first(const listHead_t *pListHead)
{
	return list_empty(pListHead) ? NULL : pListHead->pNext;
}

/// Returns the last element (before head), or NULL if empty.
static inline listHead_t *list_last(const listHead_t *pListHead)
{
	return list_empty(pListHead) ? NULL : pListHead->pPrev;
}

/// Replaces old element with new element in the list.
static inline void list_replace(listHead_t *pOld, listHead_t *pNew)
{
	MUL_DASSERT((pOld != NULL) && (pNew != NULL));
	pNew->pNext = pOld->pNext;
	pNew->pNext->pPrev = pNew;
	pNew->pPrev = pOld->pPrev;
	pNew->pPrev->pNext = pNew;
	pOld->pPrev = NULL;
	pOld->pNext = NULL;
}

/// Moves element pElm from its current list to the head of pListHead.
static inline void list_move_to_head(listHead_t *pListHead, listHead_t *pElm)
{
	_list_remove_entry(pElm->pPrev, pElm->pNext);
	list_insert_head(pListHead, pElm);
}

/// Moves element pElm from its current list to the tail of pListHead.
static inline void list_move_to_tail(listHead_t *pListHead, listHead_t *pElm)
{
	_list_remove_entry(pElm->pPrev, pElm->pNext);
	list_insert_tail(pListHead, pElm);
}

/// Splices list pSrc into pDst after position pPos.
/// After this operation, pSrc becomes empty.
static inline void list_splice_after(listHead_t *pPos, listHead_t *pSrc)
{
	if (list_empty(pSrc)) {
		return;
	}
	listHead_t *pSrcFirst = pSrc->pNext;
	listHead_t *pSrcLast = pSrc->pPrev;
	listHead_t *pPosNext = pPos->pNext;

	pPos->pNext = pSrcFirst;
	pSrcFirst->pPrev = pPos;
	pSrcLast->pNext = pPosNext;
	pPosNext->pPrev = pSrcLast;

	list_init_head(pSrc);
}

/// Splices list pSrc to the head of pDst.
static inline void list_splice_head(listHead_t *pDst, listHead_t *pSrc)
{
	list_splice_after(pDst, pSrc);
}

/// Splices list pSrc to the tail of pDst.
static inline void list_splice_tail(listHead_t *pDst, listHead_t *pSrc)
{
	if (list_empty(pSrc)) {
		return;
	}
	list_splice_after(pDst->pPrev, pSrc);
}

/// Counts the number of elements in the list (O(n) operation).
static inline int list_count(const listHead_t *pListHead)
{
	int count = 0;
	const listHead_t *pElm;
	for (pElm = pListHead->pNext; pElm != pListHead; pElm = pElm->pNext) {
		++count;
	}
	return count;
}


#if ((defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 199901L)))  \
	|| (defined(_MSC_VER) && (_MSC_VER >=1900))

/// Iterates over all elements of the list.
/// __pListHead is the list head (sentinel), __pItElm is the iterator.
/// Do not remove elements during iteration; use LIST_FOR_EACH_SAFE instead.
#define LIST_FOR_EACH(__pListHead, __pItElm)  \
for (listHead_t *__pItElm = (__pListHead)->pNext;  \
	__pItElm != (__pListHead); __pItElm = __pItElm->pNext)

/// Iterates over all elements in reverse order.
#define LIST_FOR_EACH_REVERSE(__pListHead, __pItElm)  \
for (listHead_t *__pItElm = (__pListHead)->pPrev;  \
	__pItElm != (__pListHead); __pItElm = __pItElm->pPrev)

/// Safe iteration that allows element removal during iteration.
#define LIST_FOR_EACH_SAFE(__pListHead, __pItElm)  \
for (listHead_t *__pItElm = (__pListHead)->pNext,  \
		*__pTmpNext = __pItElm->pNext;  \
	__pItElm != (__pListHead);  \
	__pItElm = __pTmpNext, __pTmpNext = __pItElm->pNext)

/// Safe reverse iteration that allows element removal.
#define LIST_FOR_EACH_REVERSE_SAFE(__pListHead, __pItElm)  \
for (listHead_t *__pItElm = (__pListHead)->pPrev,  \
		*__pTmpPrev = __pItElm->pPrev;  \
	__pItElm != (__pListHead);  \
	__pItElm = __pTmpPrev, __pTmpPrev = __pItElm->pPrev)

#endif


/// General iteration macro (iterator declared externally).
#define LIST_FOR_EACH_G(__pListHead, __pItElm)  \
for (__pItElm = (__pListHead)->pNext;  \
	__pItElm != (__pListHead); __pItElm = __pItElm->pNext)

/// General reverse iteration macro (iterator declared externally).
#define LIST_FOR_EACH_REVERSE_G(__pListHead, __pItElm)  \
for (__pItElm = (__pListHead)->pPrev;  \
	__pItElm != (__pListHead); __pItElm = __pItElm->pPrev)

/// Runs function __fn_do_on_elm on all elements of the list.
#define LIST_FOR_EACH_DO(__pListHead, __fn_do_on_elm)  \
do { listHead_t *__pLoopElm__;  \
	LIST_FOR_EACH_G(__pListHead, __pLoopElm__) {  \
		__fn_do_on_elm(__pLoopElm__); }  \
} while (0)

/// Runs function with additional parameter on all elements.
#define LIST_FOR_EACH_DO2(__pListHead, __fn_do_on_elm_p, __onElmParam)  \
do { listHead_t *__pLoopElm__;  \
	LIST_FOR_EACH_G(__pListHead, __pLoopElm__) {  \
		__fn_do_on_elm_p(__onElmParam, __pLoopElm__); }  \
} while (0)

/// Searches for the first element where __fn_matcher(element) is true.
#define LIST_SEARCH(__pListHead, __fn_matcher, __pRsltElm)  \
do {  \
	LIST_FOR_EACH_G(__pListHead, __pRsltElm) {  \
		if (__fn_matcher(__pRsltElm)) { break; }  \
	}  \
	if (__pRsltElm == (__pListHead)) { __pRsltElm = NULL; }  \
} while (0)

/// Searches with additional parameter to matcher function.
#define LIST_SEARCH_P(__pListHead, __fn_matcher, __matchFnParam1, __pRsltElm)  \
do {  \
	LIST_FOR_EACH_G(__pListHead, __pRsltElm) {  \
		if (__fn_matcher(__matchFnParam1, __pRsltElm)) { break; }  \
	}  \
	if (__pRsltElm == (__pListHead)) { __pRsltElm = NULL; }  \
} while (0)

/// Finds the first element for which p_fn() evaluates to true.
static inline listHead_t *list_find(
		listHead_t *pListHead, mulPredicateFn_t *p_fn)
{
	listHead_t *pElm;
	LIST_FOR_EACH_G(pListHead, pElm) {
		if (p_fn(pElm)) { return pElm; }
	}
	return NULL;
}

/// Finds the first element for which p_fn(pArg, element) evaluates to true.
static inline listHead_t *list_find_p(
		listHead_t *pListHead, mulP2PredicateFn_t *p_fn, const void *pArg)
{
	listHead_t *pElm;
	LIST_FOR_EACH_G(pListHead, pElm) {
		if (p_fn(pArg, pElm)) { return pElm; }
	}
	return NULL;
}

/// Insert a new entry into an ordered list.
/// pNewElm will be inserted right before the 1st element for which
/// p_fn(pNewElm, candidate) evaluates to true.
static inline void list_ordered_insert(
		listHead_t *pHead, listHead_t *pNewElm, mulP2PredicateFn_t *p_fn)
{
	MUL_DASSERT((pHead != NULL) && (pNewElm != NULL) && (p_fn != NULL));
	listHead_t *pElm;
	LIST_FOR_EACH_G(pHead, pElm) {
		if (p_fn(pNewElm, pElm)) {
			list_insert_before(pElm, pNewElm);
			return;
		}
	}
	// Insert at tail if no match found
	list_insert_tail(pHead, pNewElm);
}


#ifdef __cplusplus
}  // extern "C"
#endif

#ifdef __GNUC__

/// Finds the first element matching __fn_matcher (returns result directly).
#define LIST_FIND(__pListHead, __fn_matcher)  \
({  listHead_t *__pRsltElm;  \
	LIST_FOR_EACH_G(__pListHead, __pRsltElm) {  \
		if (__fn_matcher(__pRsltElm)) { break; }  \
	}  \
	(__pRsltElm == (__pListHead)) ? NULL : __pRsltElm;  \
})

/// Finds with additional parameter (returns result directly).
#define LIST_FIND_P(__pListHead, __fn_matcher, __matchFnParam1)  \
({  listHead_t *__pRsltElm;  \
	LIST_FOR_EACH_G(__pListHead, __pRsltElm) {  \
		if (__fn_matcher(__matchFnParam1, __pRsltElm)) { break; }  \
	}  \
	(__pRsltElm == (__pListHead)) ? NULL : __pRsltElm;  \
})

#endif

#endif  // MUL_BASE_LIST_H_
