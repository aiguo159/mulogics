/*
@file exp_seq.hpp

@ingroup mulBase
*/

#ifndef MUL_BASE_UNIT_EXP_SEQ_HPP_
#define MUL_BASE_UNIT_EXP_SEQ_HPP_

#include <queue>
#include <utility>

#include "mul/base/unit.h"

namespace mul {

enum class ValTest {
	eq,
	ne,
	le,
	lt,
	ge,
	gt
};

template <typename Val_t>
struct TestSeq {
	std::queue<std::pair<ValTest, Val_t>> evQu_;

	explicit TestSeq() = default;

	void push(ValTest vt, const Val_t &v) {
		evQu_.emplace(std::make_pair(vt, v));
	}
/*
	void test_next(const Val_t &v) {
		const auto &nxt{evQu_.front()};
		switch (nxt.first) {
		case ValTest::EQ:
			TEST_EQ(v, nxt.second);
			break;
		case ValTest::NE:
			TEST_NE(v, nxt.second);
			break;
		case ValTest::LE:
			TEST_TRUE(v <= nxt.second);
			break;
		case ValTest::LT:
			TEST_TRUE(v < nxt.second);
			break;
		case ValTest::GE:
			TEST_TRUE(v >= nxt.second);
			break;
		case ValTest::GT:
			TEST_TRUE(v > nxt.second);
			break;
		default:
			;
		}
		evQu_.pop();
	}
*/
};

}  // namespace mul

#define TEST_VAL_SEQ(__valQu, __testSeq)  \
while (!__valQu.empty() && !__testSeq.evQu_.empty()) {  \
	const auto &nxt{__testSeq.evQu_.front()};  \
	switch (nxt.first) {  \
	case ValTest::eq:  \
		TEST_EQ(__valQu.front(), nxt.second);  \
		break;  \
	case ValTest::ne:  \
		TEST_NE(__valQu.front(), nxt.second);  \
		break;  \
	case ValTest::le:  \
		TEST_TRUE(__valQu.front() <= nxt.second);  \
		break;  \
	case ValTest::lt:  \
		TEST_TRUE(__valQu.front() < nxt.second);  \
		break;  \
	case ValTest::ge:  \
		TEST_TRUE(__valQu.front() >= nxt.second);  \
		break;  \
	case ValTest::gt:  \
		TEST_TRUE(__valQu.front() > nxt.second);  \
		break;  \
	default: ;  \
	}  \
	__valQu.pop(); __testSeq.evQu_.pop();  \
}

#endif /* MUL_BASE_UNIT_EXP_SEQ_HPP_ */
