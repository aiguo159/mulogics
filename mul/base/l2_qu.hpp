/**
@file l2_qu.hpp

Linked-list based queue.

@ingroup mulBase

*/

#ifndef MUL_BASE_L2_QU_HPP_
#define MUL_BASE_L2_QU_HPP_

#include <algorithm>
#include <atomic>

#include "mul/base/defs.hpp"

namespace mul {

/// Entry with an embedded pointer to the next entry, for implementing
/// linked-list based queue.
template <typename Data_t>
struct L2QuEnt {
	L2QuEnt<Data_t> *nxt_;
	Data_t data_;

	template<class ... Types>
	explicit L2QuEnt(Types&& ... args)
		: nxt_(nullptr), data_{std::forward<Types>(args)...}
	{ }

	/*template<class ... Types>
	explicit L2QuEnt(L2QuEnt<Data_t> *nxt, Types&& ... args)
		: nxt_(nxt), data_{std::forward<Types>(args)...}
	{}*/
};

// queue observers
namespace qu_obs {

struct Noop {
	constexpr void on_push(const void *pEnt) const {}
	constexpr void on_pop(const void *pEnt) const {}
	constexpr void on_pop_all(const void *pHead) const {}
};

template <typename CntVal_t = uint64_t>
class EnqCnt {
	// Accumulated # of entries en-queued.
	std::atomic<CntVal_t> enqCnt_{0};
public:
	EnqCnt() = default;

	void on_push(const void *pEnt) { ++enqCnt_; }
	void on_pop(const void *pEnt) {}
	void on_pop_all(const void *pHead, std::size_t sz) {}

	CntVal_t enq_cnt() const {
		return enqCnt_.load();
	}
};

}  // namespace qu_obs

/// Linked-list based queue using entries with an embedded next pointer.
/// It doesn't do any dynamic memory allocation itself.
/// @tparam Data_t
template <typename Data_t, class Observer = qu_obs::Noop>
class L2Queue : public Observer {
private:
	// # of entries in the queue.
	std::atomic<std::size_t> entCnt_{0};

	L2QuEnt<Data_t> *head_ = nullptr;
	L2QuEnt<Data_t> *tail_ = nullptr;

	NO_COPY_ASSIGN_MV_T(L2Queue, Data_t, Observer);

public:
	using Ent_t = L2QuEnt<Data_t>;

	template<class ... Types>
	explicit L2Queue(Types&& ... args) : Observer{std::forward<Types>(args)...}
	{}

	inline std::size_t size() const {
		return entCnt_.load();
	}

	// pEnt->nxt_ must have been set to nullptr, which is the case if it has
	// been constructed by the constructor without later modifications.
	inline void push(Ent_t *pEnt) {
		if (!head_) {
			head_ = pEnt;
		} else {
			tail_->nxt_ = pEnt;
		}
		tail_ = pEnt;
		Observer::on_push(pEnt);
		++entCnt_;
	}

	inline Ent_t *front() {
		return head_;
	}

	inline Ent_t *back() {
		return tail_;
	}

	inline const Ent_t *front() const {
		return head_;
	}

	inline const Ent_t *back() const {
		return tail_;
	}

	inline Ent_t *pop() {
		Ent_t *p = head_;
		if (head_) {
			if (tail_ == head_) {  // only one entry.
				tail_ = head_ = nullptr;
			} else {
				head_ = head_->nxt_;
			}
			Observer::on_pop(p);
			--entCnt_;
		}
		return p;
	}

	template<typename Sz_t=std::size_t>
	inline Ent_t *pop_all(Sz_t &sz) {
		Ent_t *p = head_;
		if (head_) {
			tail_ = head_ = nullptr;
			Observer::on_pop_all(p, entCnt_);
			sz = entCnt_;
			entCnt_ = 0;
		} else {
			sz = 0;
		}
		return p;
	}

	template<class AltQu_t>
	void swap(AltQu_t &alt) {
		std::swap(head_, alt.head_);
		std::swap(tail_, alt.tail_);
		std::size_t sz = entCnt_.load();
		entCnt_.store(alt.size());
		alt.entCnt_.store(sz);
	}

	// @todo: iterator access.
};

}  // namespace mul

#endif  // MUL_BASE_L2_QU_HPP_
