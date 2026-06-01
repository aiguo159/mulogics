#include <memory>

#include <iostream>

template <class T, class A>
class Vec_val {
protected:
	Vec_val(A a = A()) : al_(a) {}
	typedef typename A::template rebind<T>::other Alty;
	Alty al_;
};

template <class T, class Ax = std::allocator<T>>
class vector : public Vec_val<T, Ax> {
public:
	typedef typename Vec_val<T, Ax>::Alty allocator_type;
	using pointer = typename allocator_type::pointer;
	pointer p;
};

int main()
{
	std::cout << sizeof(vector<int>) << "\n";
	return 0;
}
