/*

Test basic C++ functionalities:

- Basic object construction/destruction.
- Virtual destructors.
- Virtual functions.
- Global objects, (global) array of objects.
- Static objects.
- C++ mutex (mul/std).

*/

// Can't use "mul/base/defs.hpp" yet.
#include "mul/base/defs.h"
#include "mul/base/xio.h"

#include <mutex>

class XpBase {
public:
	XpBase(int nx = 0) : cnt_(nx) {
		MUL_PRINTF("%s: created %d\n", __func__, nx);
	}
	~XpBase() {
		MUL_PRINTF("XpBase done: %d\n", cnt_);
	}
	int get() const { return cnt_; }
	int inc() { return cnt_++; }

private:
	int cnt_;
};

class VirtBase {
public:
	VirtBase() = default;

	virtual ~VirtBase() = default;

	virtual int av_f1(int) = 0;

	virtual int av_f2(int x) {
		return 2 * x;
	}
};

class Vx : public VirtBase {
public:
	Vx(int v) : v_(v) {}

	virtual ~Vx() {
		MUL_PRINTF("Vx done: %d\n", v_);
	}

	int av_f1(int x) final { return x + v_; }

	int av_f2(int x)override {
		return 2 * x + v_;
	}

private:
	int v_;
};

// C++ global variable.
XpBase xpCnt{3};

// C++ global variable in file scope.
static XpBase xpb2{7};

Vx ox{92};

// An array of C++ global objects.
XpBase xpa[7] {280, 173, 101};

extern "C" {

const char *get_x(void)
{
	return "Kernel does cpp";
}

int get_cnt(void)
{
	static XpBase locCnt{18};
	xpCnt.inc();
	return xpCnt.get() + locCnt.get();
}

void test_cpp_sx(void)
{
	XpBase xbx{237};
	XpBase *nx = new XpBase(11);
	Vx *ax = new Vx{101};

	std::mutex mtx;
	mtx.lock();

	MUL_PRINTF("virtual fun: %d, %d, %d; %d\n",
			nx->get(), ax->av_f1(92), ax->av_f2(17), ox.av_f1(28));
	delete ax;
	delete nx;

	mtx.unlock();
}

}
