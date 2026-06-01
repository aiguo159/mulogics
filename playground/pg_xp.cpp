/*
pg_xp.cpp

*/

#include <iostream>
#include <time.h>
#include <sys/time.h>
#include <string_view>
#include <sstream>
#include <utility>
#include <mutex>
#include <memory>
#include <vector>

using namespace std;

struct C {
	explicit C(int x) : n(x) {
		printf("C: %p\n", this);
	}

	C(const C&x) { n = x.n;
		printf("C2: %p -> %p\n", &x, this);
	}

	int n;
};

const C mk(int n) { return C(n+2); }

template <class _Tp = void>
struct __equal_to_x {
	const _Tp rhs_;

	__equal_to_x(const _Tp &__rhs) : rhs_(__rhs) {}

	bool operator()(const _Tp &__x) const {
		return __x == rhs_;
	}
};

template <class _Tp = void>
struct __equal_to_x_r {
	const _Tp &rhs_;

	__equal_to_x_r(const _Tp &__rhs) : rhs_(__rhs) {}

	bool operator()(const _Tp &__x) const {
		return __x == rhs_;
	}
};

template <class _Tp = void>
const __equal_to_x<_Tp> equal_to_x(const _Tp &__rhs)
{
	printf("1\n");
	return __equal_to_x<_Tp>(__rhs);
};
/*
template <class _Tp = void>
__equal_to_x<_Tp> equal_to_x(const _Tp &&__rhs)
{
	printf("2\n");
	return __equal_to_x<_Tp>(__rhs);
};

template <class _Tp = void>
__equal_to_x_r<_Tp> equal_to_x(const _Tp &__rhs)
{
	return __equal_to_x_r<_Tp>(__rhs);
};
*/
/*
template <class _Tp = void>
auto equal_to_v(const _Tp &&rhs)
{
	return [rhs](const _Tp &x) { return x == rhs; };
}
*/

template <class T1, class T2 = T1>
auto equal_to_v(const T1 &&rhs)
{
	return [rhs](const T2 &x) { return x == rhs; };
}

template <class T1, class T2 = T1>
auto equal_to_r(const T1 &rhs)
{
	return [&rhs](const T2 &x) { return x == rhs; };
}

template <class T>
struct ZeroWrap : public T {
	ZeroWrap(const T &v = T()) : T(v) {}
};

template <class T = std::allocator<int>>
struct Cntnr : public ZeroWrap<T>, std::allocator<double> {
	int n_;

	Cntnr(const T &v = T()) : n_(101) {}
};

struct Cx {
	int n_;

	Cx() : n_(237) {}
};

template <class T = std::allocator<int>>
struct C3 {
	T a_;
	int n_;

	C3(const T &v = T()) : a_(v), n_(92) {}
};

template <class T = std::allocator<int>>
struct C4 : protected T {
	int n_;

	C4(const T &v = T()) : T(v), n_(280) {}
};


int main()
{
	//std::vector<int>::iterator::
	C c1 = mk(3);
	printf("%p: %d\n", &c1, c1.n);

	auto fn = equal_to_x(3);
	printf("%d, %d\n", fn(3), fn(5));

	int nx = 3;
	auto f2 = equal_to_x(nx);
	printf("%d, %d\n", f2(3), f2(5));
	int n = 1'000;

	auto fx = equal_to_v(3);
	printf("n: %d, %d\n", n, fx(nx));

	auto f3 = equal_to_r(nx);
	printf("f3: %d\n", f3(3));
	nx = 4;
	printf("f3: %d\n", f3(3));

	//Cntnr<> c;
	printf("sz: %lu, %lu, %lu; %lu, %lu\n",
		sizeof(Cntnr<>), sizeof(Cx), sizeof(C4<>), sizeof(std::vector<int>),
		sizeof(std::vector<double>));

	return 0;
}
