/**
@file stoppable_thrd.hpp

@ingroup mulBase

*/

#ifndef MUL_BASE_STOPPABLE_THRD_HPP_
#define MUL_BASE_STOPPABLE_THRD_HPP_

#include <atomic>
#include <thread>

//#include "mul/base/_int/log.hpp"
#include "mul/base/defs.hpp"

namespace mul {

namespace _priv {

inline constexpr GLOBAL_VAR const char *_arThrdStateNames[] = {
		"running", "stopping", "stopped"
};

}

class StoppableThrd : public std::thread {

public:
	enum class State {
		running = 0,
		stopping = 1,
		stopped = 2
	};

private:
	std::atomic<State> thrdState_{State::running};
	std::atomic<bool> stop_{false};

public:

	static constexpr const char *state_name(State st)
	{
		constexpr const unsigned int cnt =
				sizeof(_priv::_arThrdStateNames) / sizeof(void*);
		unsigned int idx = (unsigned int)st;
		if (idx < cnt) { return _priv::_arThrdStateNames[idx]; }
		return _priv::_arThrdStateNames[cnt - 1];
	}

	StoppableThrd() = delete;

	template<class RunFn_t, class... Args >
	explicit StoppableThrd(RunFn_t &&fn, Args &&...args)
		: std::thread(fn, args..., this)
	{}

	inline bool should_stop() const {
		return stop_;
	}

	inline void stopping() {
		update_st(State::stopping);
	}

	inline void stopped() {
		update_st(State::stopped);
	}

	template<class SigFn_t>
	void stop(SigFn_t sig_fn) {
		stop_ = true;
		sig_fn();
	}

	template<class SigFn_t>
	void stop_and_wait(SigFn_t sig_fn) {
		stop(sig_fn);
		std::thread::join();
	}

protected:

	inline void update_st(State st) {
		thrdState_ = st;
	}

	NO_COPY_ASSIGN_MV(StoppableThrd);
};

}  // namespace mul

#endif  // MUL_BASE_STOPPABLE_THRD_HPP_
