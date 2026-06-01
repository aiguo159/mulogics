/**
@file sl_list.h

@brief Singly-Linked List.

@ingroup mulBase
*/

#ifndef MUL_BASE_SL_LIST_H_
#define MUL_BASE_SL_LIST_H_

//#include "mul/base/bool.h"
//#include <stdbool.h>

#include "mul/base/defs.h"
#include "mul/base/fn_types.h"
#include "mul/base/passert.h"

#ifdef __cplusplus
extern "C" {
#endif

/// List head to be embedded in struct which will be list elements.
typedef struct slListHead {
	struct slListHead *pNext;
} slListHead_t;

#define SL_LIST_HEAD_INITIALIZER() { NULL }

#define DECL_SL_LIST_HEAD(name)  \
slListHead_t name = SL_LIST_HEAD_INITIALIZER()

/// Initializes list head.
static inline void sl_list_init_head(slListHead_t *head)
{
	head->pNext = NULL;
}

/// Returns true if list is empty.
static inline bool sl_list_empty(slListHead_t *head)
{
	return head->pNext == NULL;
}

/// Inserts new element pNewElm after existing element pCurElm.
static inline void sl_list_insert_after(
		slListHead_t *pCurElm, slListHead_t *pNewElm)
{
	MUL_DASSERT((pCurElm != NULL) && (pNewElm != NULL)
			&& (pCurElm->pNext != pNewElm));
	pNewElm->pNext = pCurElm->pNext;
	pCurElm->pNext = pNewElm;
}

/// Inserts new element pNewElm after the last element in the list with
/// element pCurElm.
/// This is an O(n) operation -- don't use sl_list if it is performance
/// with frequent tail insertions.
static inline void sl_list_insert_tail(
		slListHead_t *pCurElm, slListHead_t *pNewElm)
{
	MUL_DASSERT((pCurElm != NULL) && (pNewElm != NULL));
	while (pCurElm->pNext) { pCurElm = pCurElm->pNext; }
	pCurElm->pNext = pNewElm;
	pNewElm->pNext = NULL;
}

/// Same as @ref sl_list_insert_tail().
static inline void sl_list_append(
		slListHead_t *pCurElm, slListHead_t *pNewElm)
{
	sl_list_insert_tail(pCurElm, pNewElm);
}

/// Inserts new element pNewElm at the very beginning of the list
/// pointed to by pListHead.
static inline void sl_list_insert_head(
		slListHead_t *pListHead, slListHead_t *pNewElm)
{
	sl_list_insert_after(pListHead, pNewElm);
}

/// Removes the element after pCurElm.
/// @return
///   - the element that has been removed;
///   - or, NULL, if there is no element after pCurElm.
static inline slListHead_t *sl_list_rmv_next(slListHead_t *pCurElm)
{
	slListHead_t *pTmp = pCurElm->pNext;
	if (pTmp) {
		pCurElm->pNext = pTmp->pNext;
		pTmp->pNext = NULL;
	}
	return pTmp;
}

/// Removes all elements after pCurElm.
/// @return the head of the elements that have been removed.
static inline slListHead_t *sl_list_rmv_all_after(slListHead_t *pCurElm)
{
	slListHead_t *pTmp = pCurElm->pNext;
	pCurElm->pNext = NULL;
	return pTmp;
}

#if ((defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 199901L)))  \
	|| (defined(_MSC_VER) && (_MSC_VER >=1900))

/// Iterates over all elements of the list starting with __pFirst.
/// __pItElm is the iterator to access each element.
#define SL_LIST_FOR_EACH(__pFirst, __pItElm)  \
for (slListHead_t *__pItElm = (__pFirst); __pItElm; __pItElm = __pItElm->pNext)

/// Iterates over all elements of the list starting with __pFirst;
/// __pItElm is the iterator to access each element.
/// Safe version that will still work if __pItElm is deleted in the loop.
#define SL_LIST_FOR_EACH_SAFE(__pFirst, __pItElm)  \
for (slListHead_t *__pItElm = (__pFirst),  \
		*__pTmp = __pItElm ? __pItElm->pNext : NULL;  \
	__pItElm; __pItElm = __pTmp, __pTmp = __pTmp ? __pTmp->pNext : NULL)

#endif


/// Iterates over all elements of the list starting with __pFirst;
/// __pItElm is the iterator to access each element and it should have been
/// declared prior.
#define SL_LIST_FOR_EACH_G(__pFirst, __pItElm)  \
for (__pItElm = (__pFirst); __pItElm; __pItElm = __pItElm->pNext)

/// Runs function __fn_do_on_elm on all elements of the list pointed to by
/// __pFirst; a pointer to the list element will be passed to __fn_do_on_elm.
#define SL_LIST_FOR_EACH_DO(__pFirst, __fn_do_on_elm)  \
do { slListHead_t *__pLoopElm__;  \
	SL_LIST_FOR_EACH_G(__pFirst, __pLoopElm__) {  \
		__fn_do_on_elm(__pLoopElm__); } \
} while (0)

/// Runs function __fn_do_on_elm(__onElmParam, this_element) on all elements of
/// the list starting with __pFirst. __onElmParam and a pointer to the list
/// element will be passed to __fn_do_on_elm_p().
///@param __onElmParam: additional parameter to pass to __fn_do_on_elm.
#define SL_LIST_FOR_EACH_DO2(__pFirst, __fn_do_on_elm_p,  \
	__onElmParam)  \
do { slListHead_t *__pLoopElm__;  \
	SL_LIST_FOR_EACH_G(__pFirst, __pLoopElm__) {  \
		__fn_do_on_elm_p(__onElmParam, __pLoopElm__); } \
} while (0)

/// Searches the list starting with __pFirst for the first element
/// __fn_matcher(this_element) evaluates to TRUE.
/// A pointer to the list element will be passed to __fn_matcher(),
/// __pRsltElm points to the first matching element or NULL.
#define SL_LIST_SEARCH(__pFirst, __fn_matcher, __pRsltElm)  \
do {  \
	SL_LIST_FOR_EACH_G(__pFirst, __pRsltElm) {  \
		if (__fn_matcher(__pRsltElm)) { break; }  \
	}  \
} while (0)

/// Searches the list starting with __pFirst for the first element
/// __fn_matcher(__matchFnParam1, this_element) evaluates to TRUE.
/// Parameter __matchFnParam1 and a pointer to the list element will be passed
/// to __fn_matcher(); __pRsltElm points to the first matching element or NULL.
#define SL_LIST_SEARCH_P(__pFirst, __fn_matcher, __matchFnParam1, __pRsltElm)  \
do {  \
	SL_LIST_FOR_EACH_G(__pFirst, __pRsltElm) {  \
		if (__fn_matcher(__matchFnParam1, __pRsltElm)) { break; }  \
	}  \
} while (0)

/// Finds the first element for which p_fn() evaluates to true,
/// starting with element pFirst in the list.
/// A pointer to the list element will be passed to p_fn().
static inline slListHead_t *sl_list_find(
		slListHead_t *pFirst, mulPredicateFn_t *p_fn)
{
	slListHead_t *pElm;
	SL_LIST_FOR_EACH_G(pFirst, pElm) {
		if (p_fn(pElm)) { return pElm; }
	}
	return NULL;
}

/// Finds the first element for which p_fn() evaluates to true,
/// starting with element pFirst in the list.
/// Parameter pArg and a pointer to the list element will be passed to p_fn().
static inline slListHead_t *sl_list_find_p(
		slListHead_t *pFirst, mulP2PredicateFn_t *p_fn, const void *pArg)
{
	slListHead_t *pElm;
		SL_LIST_FOR_EACH_G(pFirst, pElm) {
		if (p_fn(pArg, pElm)) { return pElm; }
	}
	return NULL;
}

// Ordered singly linked list.

/// Insert a new entry into an ordered single linked list.
/// __pNewElm will be inserted right before the 1st element for which
/// __fn_match_elm(__pNewElm, candidate) evaluates to true.
#define SL_LIST_ORDERED_INSERT(__pListHead, __pNewElm, __fn_elm_matcher)  \
do {  \
	if ((__pListHead)->pNext == NULL) {  \
		(__pListHead)->pNext = __pNewElm; (__pNewElm)->pNext = NULL;  \
	} else {  \
		slListHead_t *__pPrevElm = NULL;  \
		slListHead_t *__pNextElm = (__pListHead)->pNext;  \
		do {  \
			if(__fn_elm_matcher(__pNewElm, __pNextElm)) { break; }  \
			__pPrevElm = __pNextElm;  \
			__pNextElm = __pNextElm->pNext;  \
		} while (__pNextElm);  \
		(__pNewElm)->pNext = __pNextElm;  \
		if(__pPrevElm) { __pPrevElm->pNext = __pNewElm; }  \
		else { (__pListHead)->pNext = __pNewElm; }  \
	}  \
} while((void)0, 0)

/// Insert a new entry into an ordered single linked list.
/// pNewElm will be inserted right before the 1st element for which
/// p_fn(pNewElm, candidate) evaluates to true.
static inline void sl_list_ordered_insert(
		slListHead_t *pHead, slListHead_t *pNewElm, mulP2PredicateFn_t *p_fn)
{
	MUL_DASSERT((pHead != NULL) && (pNewElm != NULL) && (p_fn != NULL));
	if (pHead->pNext == NULL) {
		pHead->pNext = pNewElm;
		pNewElm->pNext = NULL;
	} else {
		slListHead_t *pPrev = pHead;
		slListHead_t *pNxt = pHead->pNext;
		while (pNxt) {
			if (p_fn(pNewElm, pNxt)) { break; }
			pPrev = pNxt;
			pNxt = pNxt->pNext;
		}
		pNewElm->pNext = pNxt;
		pPrev->pNext = pNewElm;
	}
}


#ifdef __cplusplus
}  // extern "C"
#endif

#ifdef __GNUC__

/// Finds the first element for which __fn_matcher(this_element) evaluates
/// to TRUE in the list starting with __pFirst.
/// A pointer to the list element will be passed to __fn_matcher(),
/// result is a pointer pointing to the first matching element or NULL (no match).
#define SL_LIST_FIND(__pFirst, __fn_matcher)  \
({  slListHead_t *__pRsltElm;  \
	SL_LIST_FOR_EACH_G(__pFirst, __pRsltElm) {  \
		if (__fn_matcher(__pRsltElm)) { break; }  \
	}  \
	__pRsltElm;  \
})

/// Finds the first element for which __fn_matcher(__matchFnParam1, this_element)
/// evaluates to TRUE in the list starting with __pFirst.
/// A pointer to the list element will be passed to __fn_matcher(),
/// result is a pointer pointing to the first matching element or NULL (no match).
#define SL_LIST_FIND_P(__pFirst, __fn_matcher, __matchFnParam1)  \
({  slListHead_t *__pRsltElm;  \
	SL_LIST_FOR_EACH_G(__pFirst, __pRsltElm) {  \
		if (__fn_matcher(__matchFnParam1, __pRsltElm)) { break; }  \
	}  \
	__pRsltElm;  \
})

#endif

#endif  // MUL_BASE_SL_LIST_H_
