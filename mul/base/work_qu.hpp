/**
@file work_qu.hpp

@ingroup mulBase

*/

#ifndef MUL_BASE_WORK_QU_HPP_
#define MUL_BASE_WORK_QU_HPP_

#include <memory>
#include <mutex>
#include <thread>
#include <tuple>

#include "mul/base/_int/log.hpp"
#include "mul/base/arr_cntrs.hpp"
#include "mul/base/defs.hpp"
#include "mul/base/l2_qu.hpp"
//#include "mul/base/obj_man.hpp"
#include "mul/base/obj/name.hpp"
#include "mul/base/semaphore.hpp"

namespace mul {

namespace qu_policy {

struct None {
	constexpr bool chk(std::size_t waitQuSz, std::size_t procQuSz) const {
		return true;
	}
};

struct LimitWaitSz {
	const std::size_t szLimit_;

	LimitWaitSz(std::size_t szMax) : szLimit_(szMax) {}

	bool chk(std::size_t waitQuSz, std::size_t procQuSz) const {
		return waitQuSz < szLimit_;
	}
};

struct LimitTotSz {
	const std::size_t szLimit_;

	LimitTotSz(std::size_t szMax) : szLimit_(szMax) {}

	bool chk(std::size_t waitQuSz, std::size_t procQuSz) const {
		return (waitQuSz + procQuSz) < szLimit_;
	}
};

}  // namespace qu_policy

namespace qu_proc {

enum class DiscReason {
	/// Can't allocate Qu entry memory.
	noMem,
	/// Qu processing has been/is being stopped.
	stopped,
};

/// Observer for queue processing; all methods are invoked with the same thread
/// that processes the queue.
template <typename Data_t>
struct DummyObsvr {
	/// To invoke before queued data d is processed.
	inline constexpr void pre_proc(const Data_t &d) const {}

	/// To invoke after d is enqued.
	inline constexpr void enqued(const Data_t &d) const {}

	/// To invoke when d is not put into queue due to queue policy.
	inline constexpr void pre_reject(const Data_t &d) const {}

	/// To invoke before d is discarded (obj destruction, work-qu stopping).
	inline constexpr void pre_discard(const Data_t &d, DiscReason reason) const
	{}
};

/// Queue processor.
template <typename Data_t>
struct Noop {
	/// Processes queued data.
	inline constexpr void proc(Data_t &&d) const {}

	/// Action after d is enqueued.
	inline constexpr void on_qued(Data_t &d) const {}

	/// Processes data that was not put into queue due to queue policy.
	inline constexpr void on_reject(Data_t &&d) const {}

	/// Processes data to be discarded (obj destruction, work-qu stopping).
	inline constexpr void on_discard(Data_t &&d, DiscReason reason) const {}

	inline constexpr void pre_start() const {}

	inline constexpr void to_stop() const {}

	inline constexpr void on_stopped() const {}
};

/// @brief  Queue observer that collects statistics on queue processing.
/// @tparam Data_t: data type of queue items
/// @tparam CntrVal_t: value type of counters; must be integral type;
/// 	default is uint64_t.
template <typename Data_t, typename CntrVal_t=uint64_t>
class DoStats : public DummyObsvr<Data_t> {
public:
	enum class CntrIdx : unsigned int {
		enq = 0,
		proc = 1,
		rej = 2,
		discNoMem = 3,
		discStop = 4
	};

	static inline constexpr const char *arCntrNames[] {
		"enqueued",
		"processed",
		"rejected",
		"discarded-nomem",
		"discarded-stop"
	};

private:
	ArrCntrs<std::atomic<CntrVal_t>, 5, const char*, arCntrNames, CntrIdx>
			cnts_;

public:
	inline void pre_proc(const Data_t &d) {
		cnts_.inc(CntrIdx::proc);
	}

	inline void enqued(const Data_t &d) {
		cnts_.inc(CntrIdx::enq);
	}

	inline void pre_reject(const Data_t &d) {
		cnts_.inc(CntrIdx::rej);
	}

	inline void pre_discard(const Data_t &d, DiscReason reason) {
		if (reason == DiscReason::noMem) {
			cnts_.inc(CntrIdx::discNoMem);
		} else {
			cnts_.inc(CntrIdx::discStop);
		}
	}
};

/*
template <typename Data_t, class Proc1_t, class Proc2_t>
struct Seq2 : public Proc1_t, public Proc2_t {

	template<typename Tp1_t, class ... Types>
	explicit Seq2(const Tp1_t &p1Args, Types ... args)
		: Proc1_t(std::make_from_tuple<Proc1_t>(p1Args)), Proc2_t(args...)
	{}

	inline void proc(Data_t &&d) {
		Proc1_t::proc(d);
		Proc2_t::proc(d);
	}

	inline void on_qued(Data_t &d) {
		Proc1_t::on_qued(d);
		Proc2_t::on_qued(d);
	}

	inline void on_reject(Data_t &&d) {
		Proc1_t::on_reject(d);
		Proc2_t::on_reject(d);
	}

	inline void on_discard(Data_t &&d) {
		Proc1_t::on_discard(d);
		Proc2_t::on_discard(d);
	}

	inline void pre_start() {
		Proc1_t::pre_start();
		Proc2_t::pre_start();
	}

	inline void to_stop() {
		Proc1_t::to_stop();
		Proc2_t::to_stop();
	}

	inline void on_stopped() {
		Proc1_t::on_stopped();
		Proc2_t::on_stopped();
	}
};
*/

enum class ThrdState : unsigned int {
	init = 0,
	running = 1,
	stopping = 2,
	stopped = 3,
	done = 4
};

enum class RunState : unsigned int {
	notRunning = 0,
	waiting = 1,
	processing = 2
};

/// What to do with entries in the queue when stopping.
enum class OnStopPolicy {
	/// Discard all entries.
	discard,
	/// Process all entries.
	process,
	/// Keep entries in the queue; they will be processed when processing
	/// is resumed or discarded upon object destruction.
	keepInQu
};

namespace _priv {

inline constexpr GLOBAL_VAR const char *_arThrdStateNames[] {
	"init", "running", "stopping", "stopped", "done", "invalid"
};

inline constexpr GLOBAL_VAR const char *_arRunStateNames[] = {
	"not-running", "waiting", "processing", "invalid"
};

}

constexpr const char *thrd_state(qu_proc::ThrdState st)
{
	constexpr const unsigned int cnt =
			sizeof(_priv::_arThrdStateNames) / sizeof(void*);
	unsigned int idx = (unsigned int)st;
	if (idx < cnt) { return _priv::_arThrdStateNames[idx]; }
	return _priv::_arThrdStateNames[cnt - 1];
	//return _arThrdStateNames[(unsigned int)(st)];
}

constexpr const char *run_state(qu_proc::RunState st)
{
	constexpr const unsigned int cnt =
			sizeof(_priv::_arRunStateNames) / sizeof(void*);
	unsigned int idx = (unsigned int)st;
	if (idx < cnt) { return _priv::_arRunStateNames[idx]; }
	return _priv::_arRunStateNames[cnt - 1];
}

}  // namespace qu_proc

namespace {
	template <typename Data_t>
	using WorkQuEnt = L2QuEnt<Data_t>;

	inline constexpr const char arWorkQuName[] = "mul::WorkQu";
}

template <typename Data_t, class QuProc,
		class QuObserver = qu_proc::DummyObsvr<Data_t>,
		class QuPolicy = qu_policy::None,
		HasUname_c QuName = EmptyUname,
		template<typename> typename Allocator_t = std::allocator>
class WorkQu : public QuProc, public QuObserver, public QuPolicy, public QuName,
	public Allocator_t<WorkQuEnt<Data_t>>
{
private:
	/*using OmAutoRegister_t = om::AutoRegister<WorkQu<Data_t, QuProc, QuObserver,
			QuPolicy, arWorkQuName, Allocator_t>>;*/
	using ThrdState = qu_proc::ThrdState;
	using QuEnt_t = WorkQuEnt<Data_t>;

	static constexpr const int QU_ENT_SZ = sizeof(QuEnt_t);

	std::mutex stMtx_;
	std::mutex quMtx_;
	BinSem notifier_{false};
	std::atomic<ThrdState> thrdState_{ThrdState::init};
	std::atomic<qu_proc::RunState> runState_{qu_proc::RunState::notRunning};
	std::atomic<bool> stop_{false};
	std::atomic<uint64_t> procSz_{0};
	L2Queue<Data_t, qu_obs::EnqCnt<>> evQu_{};
	std::atomic<qu_proc::OnStopPolicy> stopPolicy_;
	std::unique_ptr<std::jthread> procThrd_;

public:

	// Arguments tp_1, tp_2 and tp_3 must be tuples of constructor arguments.
	template<typename Tp1_t, typename Tp2_t, typename Tp3_t, class ... Types>
	explicit WorkQu(qu_proc::OnStopPolicy stopPolicy, Tp1_t &&procArgs,
			Tp2_t &&obsvrArgs, Tp3_t &&policyArgs, Types &&... allocArgs)
		: QuProc(std::make_from_tuple<QuProc>(std::forward<Tp1_t>(procArgs))),
			QuObserver(std::make_from_tuple<QuObserver>(std::forward<Tp2_t>(obsvrArgs))),
			QuPolicy(std::make_from_tuple<QuPolicy>(
					std::forward<Tp3_t>(policyArgs))),
			Allocator_t<WorkQuEnt<Data_t>>(std::forward<Types>(allocArgs)...),
			stopPolicy_(stopPolicy)
	{}

	template<class ... Types>
	explicit WorkQu(qu_proc::OnStopPolicy stopPolicy, const QuProc &p1,
			const QuObserver &p2, const QuPolicy &p3, Types &&... args)
		: QuProc(p1), QuObserver(p2), QuPolicy(p3),
			Allocator_t<WorkQuEnt<Data_t>>(std::forward<Types>(args)...),
			stopPolicy_(stopPolicy)
	{}

	virtual ~WorkQu() {
		stop_and_wait();
		{
			std::lock_guard<std::mutex> lk(quMtx_);
			discard_qued();
		}
	}

	qu_proc::ThrdState thread_state() const {
		return thrdState_;
	}

	qu_proc::RunState run_state() const {
		return runState_;
	}

	template<class ... Types>
	bool enq(Types ... args) EXCL_LOCK(quMtx_) {
		if (QuPolicy::chk(evQu_.size(),
				procSz_.load(std::memory_order_relaxed)))
		{
			QuEnt_t *pe = Allocator_t<QuEnt_t>::allocate(1);
			if (pe) {
				fn::construct<QuEnt_t>(pe, args...);
				{
					std::lock_guard<std::mutex> lk(quMtx_);
					evQu_.push(pe);
					QuObserver::enqued(pe->data_);
					QuProc::on_qued(pe->data_);
				}
				notifier_.post();
				return true;
			} else {
				Data_t d{args...};
				QuObserver::pre_discard(d, qu_proc::DiscReason::noMem);
				QuProc::on_discard(std::move(d), qu_proc::DiscReason::noMem);
			}
		} else {
			Data_t d{args...};
			QuObserver::pre_reject(d);
			QuProc::on_reject(std::move(d));
		}
		return false;
	}

	void start() EXCL_LOCK(stMtx_) {
		{
			std::lock_guard<std::mutex> lk(stMtx_);
			if ( (thrdState_ == ThrdState::init)
					|| (thrdState_ == ThrdState::stopped)
					|| (thrdState_ == ThrdState::done) ) {
				;
			} else {
				_MLOG_DBG( () << QuName::uname()
						<< ": can't start processing thread at state '"
						<< qu_proc::thrd_state(thrdState_) << "'" );
				return;
			}
			stop_ = false;
			thrdState_ = ThrdState::running;
			_MLOG_DBG( () << QuName::uname() << ": started" );
		}
		QuProc::pre_start();
		bool notify = false;
		{
			std::lock_guard<std::mutex> lk(quMtx_);
			if (evQu_.size() > 0) {
				notify = true;
			}
		}
		procThrd_.reset(new std::jthread(
				&WorkQu<Data_t, QuProc, QuObserver, QuPolicy, QuName,
						Allocator_t>::proc_loop,
				this));
		if (notify) {
			notifier_.post();
		}
	}

	void stop() EXCL_LOCK(stMtx_) {
		{
			std::lock_guard<std::mutex> lk(stMtx_);
			if (thrdState_ != ThrdState::running) {
				_MLOG_DBG( () << QuName::uname()
						<< ": can't stop processing thread at state '"
						<< qu_proc::thrd_state(thrdState_) << "'." );
				return;
			} else {
				if (stop_) {
					_MLOG_DBG( () << QuName::uname()
							<< ": attempt to stop processing thread is ignored"
							" since it has been instructed to stop already." );
					return;
				}
			}
			stop_ = true;
		}
		QuProc::to_stop();
		_MLOG_DBG( () << QuName::uname() << ": to stop" );
		// Wake up processing thread if it is waiting (sleeping).
		notifier_.post();
	}

	void wait() EXCL_LOCK(stMtx_) {
		std::jthread *pt;
		{
			std::lock_guard<std::mutex> lk(stMtx_);
			ThrdState st = thrdState_;
			if ( (st == ThrdState::done)
					|| (st == ThrdState::init) )
			{
				_MLOG_DBG( () << QuName::uname()
						<< ": processing thread not running: '"
						<< qu_proc::thrd_state(st) << "'." );
				return;
			}

			pt = procThrd_.get();
			if (pt == nullptr) {
				_MLOG_DBG( () << QuName::uname()
						<< ": attempt to wait on processing thread is ignored"
						" since it has finished already or is being waited "
						"somewhere else." );
				return;
			}
			if (!stop_) {
				_MLOG_DBG( () << QuName::uname()
						<< ": attempt to wait on processing thread is ignored"
						" since it has not been instructed to stop." );
				return;
			}
			pt = procThrd_.release();
		}
		if (pt) {
			pt->join();
			delete pt;
			update_st(ThrdState::done);
		}
	}

	void stop_and_wait() EXCL_LOCK(stMtx_) {
		stop();
		wait();
	}

protected:

	inline void update_st(ThrdState st) EXCL_LOCK(stMtx_) {
		std::lock_guard<std::mutex> lk(stMtx_);
		thrdState_ = st;
	}

	inline void discard_qued() {
		std::size_t sz;
		QuEnt_t *px = evQu_.pop_all(sz);
		if (sz > 0) {
			_MDBG_VERBOSE( () << QuName::uname()
					<< ": to discard " << sz << " entries" );
		}
		while (px) {
			QuObserver::pre_discard(px->data_, qu_proc::DiscReason::stopped);
			QuProc::on_discard(std::move(px->data_),
					qu_proc::DiscReason::stopped);
			QuEnt_t *nxt = px->nxt_;
			Allocator_t<QuEnt_t>::deallocate(px, 1);
			px = nxt;
		}
	}

	inline void proc_list(QuEnt_t *px) {
		while (px) {
			QuObserver::pre_proc(px->data_);
			QuProc::proc(std::move(px->data_));
			procSz_.fetch_sub(1, std::memory_order_relaxed);
			QuEnt_t *nxt = px->nxt_;
			Allocator_t<QuEnt_t>::deallocate(px, 1);
			px = nxt;
		}
	}

	void proc_loop() EXCL_LOCK(quMtx_, stMtx_) {
		while (!stop_.load(std::memory_order_acquire)) {
			runState_ = qu_proc::RunState::waiting;
			_MDBG_VERBOSE( () << QuName::uname()
					<< ": proc waiting" );
			notifier_.wait();
			_MDBG_VERBOSE( () << QuName::uname() << ": proc woke-up" );

			runState_ = qu_proc::RunState::processing;
			do {
				QuEnt_t *px;
				std::size_t sz;
				{
					std::lock_guard<std::mutex> lk(quMtx_);
					px = evQu_.pop_all(sz);
				}
				if (sz < 1) { break; }
				procSz_.store(sz, std::memory_order_relaxed);

				_MDBG_VERBOSE( () << QuName::uname()
						<< ": to process " << sz << " entries" );
				proc_list(px);
			} while (true);
		}

		update_st(ThrdState::stopping);

		switch (stopPolicy_) {
		case qu_proc::OnStopPolicy::discard:
			{
				std::lock_guard<std::mutex> lk(quMtx_);
				if (evQu_.size() > 0) {
					discard_qued();
				}
			}
			break;

		case qu_proc::OnStopPolicy::process:
			{
				std::lock_guard<std::mutex> lk(quMtx_);
				if (evQu_.size() > 0) {
					std::size_t sz;
					QuEnt_t *px = evQu_.pop_all(sz);
					procSz_.store(sz, std::memory_order_relaxed);
					_MDBG_VERBOSE( () << QuName::uname()
							<< ": stopping, to process the remaining "
							<< sz << " entries" );
					proc_list(px);
				}
			}
			break;
		default:
			;
		}

		update_st(ThrdState::stopped);
		runState_ = qu_proc::RunState::notRunning;
		QuProc::on_stopped();
	}

	NO_COPY_ASSIGN_MV_T(WorkQu, Data_t, QuProc, QuObserver, QuPolicy,
			QuName, Allocator_t);
};

}  // namespace mul

#endif  // MUL_BASE_WORK_QU_HPP_
