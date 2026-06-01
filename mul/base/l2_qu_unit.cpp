/*
@file l2_qu_unit.cpp

*/

#include "mul/base/l2_qu.hpp"

#include "mul/base/unit.h"

using namespace mul;

TEST_FN(L2Queue, ops, eMulUtContinueOnFail, {
	L2Queue<int> qu;
	using Ent_t = L2Queue<int>::Ent_t;
	TEST_EQ(nullptr, qu.front());
	TEST_EQ(nullptr, qu.back());
	qu.push(new Ent_t(101));

	Ent_t *p = qu.pop();
	TEST_EQ(101, p->data_);
	TEST_EQ(nullptr, qu.front());
	TEST_EQ(nullptr, qu.back());

	qu.push(p);
	TEST_EQ(1, qu.size());
	TEST_EQ(p, qu.front());
	TEST_EQ(p, qu.back());

	qu.push(new Ent_t(280));
	qu.push(new Ent_t(92));
	Ent_t *x = new Ent_t(237);
	qu.push(x);
	TEST_EQ(4, qu.size());
	TEST_EQ(p, qu.front());
	TEST_EQ(x, qu.back());
	TEST_EQ(p, qu.front());
	TEST_EQ(x, qu.back());

	L2Queue<int> q2;
	qu.swap(q2);
	TEST_EQ(4, q2.size());
	TEST_EQ(0, qu.size());
	TEST_EQ(nullptr, qu.front());
	TEST_EQ(nullptr, qu.back());
	TEST_EQ(p, q2.front());
	TEST_EQ(x, q2.back());

	p = q2.pop();
	TEST_EQ(101, p->data_);
	delete p;

	p = q2.pop();
	TEST_EQ(280, p->data_);
	delete p;

	p = q2.pop();
	TEST_EQ(92, p->data_);
	delete p;

	p = q2.pop();
	TEST_EQ(237, p->data_);
	delete p;

	TEST_EQ(0, q2.size());
	TEST_EQ(nullptr, q2.front());
	TEST_EQ(nullptr, q2.back());
})

TEST_FN(L2Queue, obs, eMulUtContinueOnFail, {
	L2Queue<int, qu_obs::EnqCnt<>> qu;
	using Ent_t = L2Queue<int>::Ent_t;
	qu.push(new Ent_t(101));

	TEST_EQ(1, qu.enq_cnt());
	TEST_EQ(1, qu.size());

	Ent_t *p = qu.pop();
	TEST_EQ(1, qu.enq_cnt());
	TEST_EQ(0, qu.size());

	qu.push(p);
	qu.push(new Ent_t(280));
	qu.push(new Ent_t(92));
	qu.push(new Ent_t(237));
	TEST_EQ(5, qu.enq_cnt());
	TEST_EQ(4, qu.size());

	std::size_t sz;
	p = qu.pop_all(sz);
	TEST_EQ(5, qu.enq_cnt());
	TEST_EQ(0, qu.size());
	while (p) {
		Ent_t *x = p->nxt_;
		delete p;
		p = x;
	}
})
