/**
@file proxy.hpp

Object proxy helpers.

@ingroup mulBase

*/

#ifndef MUL_BASE_OBJ_PROXY_HPP_
#define MUL_BASE_OBJ_PROXY_HPP_

#include <concepts>
#include <memory>
#include <utility>

namespace mul {

// Object proxies {

/// Concept for object proxy: provides pointer-like access to an underlying
/// object.
template<class T>
concept ObjProxy_c = requires(T x, const T cx) {
	typename T::element_type;
	{ x.get() } -> std::same_as<typename T::element_type*>;
	{ x.operator->() } -> std::same_as<typename T::element_type*>;
	{ x.operator*() } -> std::same_as<typename T::element_type&>;
	requires std::same_as<decltype(cx.get()), typename T::element_type*>
			|| std::same_as<decltype(cx.get()), const typename T::element_type*>;
	requires std::same_as<decltype(cx.operator->()), typename T::element_type*>
			|| std::same_as<decltype(cx.operator->()),
					const typename T::element_type*>;
	requires std::same_as<decltype(cx.operator*()), typename T::element_type&>
			|| std::same_as<decltype(cx.operator*()),
					const typename T::element_type&>;
};

// 0-cost proxy: object wraps {

/// Meet the requirements of ObjProxy_c.
/// Wrap a private object instance and provide ObjProxy_c interface.
template<typename T>
class PrivateInst {
	T obj_;
public:
	using element_type = T;

	template <class ... Types>
	PrivateInst(Types&& ... args) : obj_{std::forward<Types>(args)...}
	{}

	T *get() noexcept {
		return &obj_;
	}

	const T *get() const noexcept {
		return &obj_;
	}

	// Overloading the -> operator.
	T* operator->() noexcept {
		return &obj_;
	}

	// Overloading the -> operator, const version.
	const T* operator->() const noexcept {
		return &obj_;
	}

	T& operator* () noexcept {
		return obj_;
	}

	const T& operator* () const noexcept {
		return obj_;
	}
};

/// Meet the requirements of ObjProxy_c.
/// Wrap a reference of an object and provide ObjProxy_c interface.
template<typename T>
class RefWrap {
	T &obj_;
public:
	using element_type = T;

	explicit RefWrap(T &obj) noexcept : obj_{obj}
	{}

	T *get() noexcept {
		return &obj_;
	}

	const T *get() const noexcept {
		return &obj_;
	}

	// Overloading the -> operator.
	T* operator->() noexcept {
		return &obj_;
	}

	// Overloading the -> operator, const version.
	const T* operator->() const noexcept {
		return &obj_;
	}

	T& operator* () noexcept {
		return obj_;
	}

	const T& operator* () const noexcept {
		return obj_;
	}
};

/// Meet the requirements of ObjProxy_c.
/// Proxy wrap of a pointer that should be valid permanently.
template<typename T>
class PermPtrWrap {
	T *obj_;
public:
	using element_type = T;

	explicit PermPtrWrap(T *obj) noexcept : obj_{obj}
	{}

	T *get() noexcept {
		return obj_;
	}

	// Overloading the -> operator.
	T* operator->() noexcept {
		return obj_;
	}

	const T *get() const noexcept {
		return obj_;
	}

	// Overloading the -> operator, const version.
	const T* operator->() const noexcept {
		return obj_;
	}

	T& operator* () noexcept {
		return *obj_;
	}

	const T& operator* () const noexcept {
		return *obj_;
	}
};

/// A std::shared_ptr<> meets the requirements of ObjProxy_c.
template<typename T>
using SharedPtr = std::shared_ptr<T>;

/// A std::unique_ptr<> meets the requirements of ObjProxy_c.
template<typename T>
using UniquePtr = std::unique_ptr<T>;

// } 0-cost proxy: object wraps


// Sometimes we need a polymorphic pointer to a proxy, so we have to use this,
// with virtual function overhead.

/// Base class that meets the requirements of ObjProxy_c.
template<typename T>
struct ObjProxy {
	using Underlying_t = T;
	using element_type = T;

	virtual ~ObjProxy() = default;
	virtual T *get() = 0;
	virtual const T *get() const = 0;

	// Overloading the -> operator.
	T* operator->() noexcept {
		return this->get();
	}

	// Overloading the -> operator, const version.
	const T* operator->() const noexcept {
		return this->get();
	}

	element_type& operator* () noexcept {
		return *(this->get());
	}

	const element_type& operator* () const noexcept {
		return *(this->get());
	}
};

/// Wraps an ObjProxy_c object, providing the interface of ObjProxy<>.
template<ObjProxy_c BackendProxy>
class WrapProxy : public ObjProxy<typename BackendProxy::element_type> {

	BackendProxy back_;

public:
	using Underlying_t = BackendProxy::element_type;
	using element_type = BackendProxy::element_type;

	template <class ... Types>
	explicit WrapProxy(Types&& ... args)
		: back_{std::forward<Types>(args)...}
	{}

	virtual ~WrapProxy() = default;

	element_type *get() final {
		return back_.get();
	}

	const element_type *get() const final {
		return back_.get();
	}

	// When used as an ObjProxy_c via WrapProxy<> directly instead of through
	// ObjProxy<>, the following functions provide direct access to the
	// underlying object, bypassing the virtual function overhead.

	element_type* operator->() noexcept {
		return back_.get();
	}

	// Overloading the -> operator, const version.
	const element_type* operator->() const noexcept {
		return back_.get();
	}

	element_type& operator* () noexcept {
		return *back_.get();
	}

	const element_type& operator* () const noexcept {
		return *back_.get();
	}
};

template<typename T>
using PrivInstProxy = WrapProxy<PrivateInst<T>>;

template<typename T>
using PermPtrProxy = WrapProxy<PermPtrWrap<T>>;

template<typename T>
using RefProxy = WrapProxy<RefWrap<T>>;

template<typename T>
using SharedProxy = WrapProxy<std::shared_ptr<T>>;

template<typename T, class Deleter = std::default_delete<T>>
using UniPtrProxy = WrapProxy<std::unique_ptr<T, Deleter>>;

// }

}  // namespace mul

#endif  // MUL_BASE_OBJ_PROXY_HPP_
