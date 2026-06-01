/*
@file work_qu_unit.cpp

*/

#include "mul/base/work_qu.hpp"

#include <chrono>
#include <iostream>

#include "mul/base/_int/log2std.hpp"
#include "mul/base/unit.h"
#include "mul/base/unit/exp_seq.hpp"

using namespace mul;


std::condition_variable cv_;

template <typename Data_t>
struct ProcData : public mul::qu_proc::Noop<Data_t> {
	std::queue<Data_t> dataSeq_;

	int nx_;

	explicit ProcData(int x) : nx_{x} {
		std::cout << "normal construct: " << nx_ << "\n";
	}

	/*ProcData(const ProcData &t) {
		nx = t.nx;
		std::cout << "copy construct\n";
	}

	ProcData(const ProcData &&t) {
		nx = t.nx;
		std::cout << "move construct\n";
	}*/

	std::queue<Data_t> &get_data_seq() {
		return dataSeq_;
	}

	/// Processes queued data.
	void proc(Data_t &&d) {
		//std::cout << "proc: " << d << "\n";
		dataSeq_.push(d);
	}
/*
	/// Processes data that was not put into queue due to queue policy.
	void on_reject(Data_t &&d) const {
		std::cout << "rejected: " << d << "\n";
	}

	/// Processes data to be discarded (obj destruction, work-qu stopping).
	void on_discard(Data_t &&d, mul::qu_proc::DiscReason reason) const {
		std::cout << "discard: " << d << "\n";
	}
*/
};
/*
struct DataOrder {
	int rejExp_;
	DataOrder(int rejExp) : rejExp_(rejExp) {}

	int proc(int &&d) {
		static int nx = 5;
		TEST_START(eMulUtFollowGlobalOnFail);
		TEST_EQ(nx, d);
		TEST_END();
	}

	void on_reject(int &&d) const {
		TEST_SEQ(eMulUtFollowGlobalOnFail,
			TEST_EQ(rejExp_, d);
		);
	}

	constexpr void on_discard(int &&d) const {}
};
*/

template <class TS_t>
void test_setup(TS_t &testSeq)
{
	testSeq.push(ValTest::eq, 5);
	testSeq.push(ValTest::eq, 6);
	testSeq.push(ValTest::eq, 7);
}

TEST_FN(WorkQu, ops, eMulUtContinueOnFail, {
	log::set_int_log2std();

	mul::WorkQu<int, ProcData<int>> wq{
		qu_proc::OnStopPolicy::process,
		std::make_tuple(1), std::tuple<>{}, std::tuple<>{}
	};

	TestSeq<int> testSeq;
	test_setup(testSeq);

	TEST_TRUE(wq.enq(5));
	TEST_TRUE(wq.enq(6));
	TEST_TRUE(wq.enq(7));

	wq.start();
	wq.stop_and_wait();

	TEST_VAL_SEQ(wq.get_data_seq(), testSeq);

	TEST_TRUE(wq.enq(5));
	wq.start();
	std::this_thread::sleep_for (std::chrono::milliseconds(10));
	TEST_TRUE(wq.enq(6));
	TEST_TRUE(wq.enq(7));

	wq.stop_and_wait();
	test_setup(testSeq);
	TEST_VAL_SEQ(wq.get_data_seq(), testSeq);
})


