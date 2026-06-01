/**
@file loop_adder.hpp

@ingroup mulBase

*/

#ifndef MUL_TEST_LOOP_ADDER_HPP_
#define MUL_TEST_LOOP_ADDER_HPP_

#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>

namespace mul {
	struct Adder {
		std::mutex mx_;
		int cnt_{0};

		void busy_loop(int n) {
			for (int i{0}; i < n; ++i) {
				std::lock_guard<std::mutex> lk(mx_);
				++cnt_;
			}
		}

		void do_wait_loop(int n, int wait_us) {
			for (int i{0}; i < n; ++i) {
				std::lock_guard<std::mutex> lk(mx_);
				++cnt_;
				std::this_thread::sleep_for(std::chrono::microseconds(wait_us));
			}
		}
	};
}  // namespace mul

#endif  // MUL_TEST_LOOP_ADDER_HPP_
