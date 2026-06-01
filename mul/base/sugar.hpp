/**
@file sugar.hpp

@brief Utility sugar for factories, singleton/multiton patterns,
null-terminated C-string to std::input_rannge and string conversion helpers.

Provides:
- `ObjFactory` and `DefaultFactory` for allocator-aware object creation.
- `Singleton`, `Multiton`, `InitSingleton`, `InitMultiton` helpers.
- 'CNtsInputRng' for treating C-string as an input range.
- `to_str` overload family and `concat2str`.

@ingroup mulBase

*/

#ifndef MUL_BASE_SUGAR_HPP_
#define MUL_BASE_SUGAR_HPP_

#include <cassert>
#include <concepts>
#include <iterator>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

#include "mul/base/defs.hpp"

namespace mul {

/// Factory to simplify constructing objects with allocator support and per-call
/// constructor arguments.
///
/// Unlike `DefaultFactory`, this factory does not store constructor arguments.
/// Callers pass construction arguments directly to each `make()` / `mk_*()`
/// invocation.
///
/// @tparam T The object type to construct.
/// @tparam Allocator_t Allocator template used for raw storage allocation.
///
/// @code
///   std::pmr::monotonic_buffer_resource mr;
///   mul::ObjFactory<MyType, std::pmr::polymorphic_allocator> fx{&mr};
///
///   MyType *p = fx.make(7, "alpha");
///   auto up = fx.mk_unique(8, "beta");
///   auto sp = fx.mk_shared(9, "gamma");
///
///   fx.destroy(p);
/// @endcode
template<typename T, template<typename> typename Allocator_t = std::allocator>
struct ObjFactory : public Allocator_t<T> {
	/// Type alias for the value type produced by this factory.
	/// This can be used for template metaprogramming or SFINAE checks.
	using value_type = T;

	/// Construct factory with default-initialized allocator state.
	ObjFactory() = default;

	/// Construct factory with allocator construction arguments.
	/// @param alloc_args Arguments forwarded to `Allocator_t<T>` constructor.
	template<class... AllocArgs>
		requires std::constructible_from<Allocator_t<T>, AllocArgs...>
	explicit ObjFactory(AllocArgs&&... alloc_args)
			: Allocator_t<T>(std::forward<AllocArgs>(alloc_args)...)
	{}

	/// Deleter for allocator-owned objects created by this factory.
	struct UniqueDeleter {
		Allocator_t<T> alloc_;

		explicit UniqueDeleter(Allocator_t<T> alloc) : alloc_(std::move(alloc))
		{}

		void operator()(T *p) noexcept {
			if (!p) { return; }
			p->~T();
			std::allocator_traits<Allocator_t<T>>::deallocate(alloc_, p, 1);
		}
	};

	/// Unique pointer type returned by mk_unique().
	using unique_ptr_type = std::unique_ptr<T, UniqueDeleter>;

	/// Allocate storage and construct one `T` using per-call args.
	/// @param args Arguments forwarded to `T` constructor.
	/// @return Pointer to the newly-constructed object.
	template<class... Args>
	inline T* make(Args&&... args) {
		Allocator_t<T> &alloc = static_cast<Allocator_t<T>&>(*this);
		T *p = std::allocator_traits<Allocator_t<T>>::allocate(alloc, 1);
		try {
			new (p) T(std::forward<Args>(args)...);
		} catch (...) {
			std::allocator_traits<Allocator_t<T>>::deallocate(alloc, p, 1);
			throw;
		}
		return p;
	}

	/// Construct a `std::unique_ptr<T>` using per-call args.
	/// @param args Arguments forwarded to `T` constructor.
	/// @return `std::unique_ptr<T>` owning the newly-constructed object.
	template<class... Args>
	inline unique_ptr_type mk_unique(Args&&... args) {
		Allocator_t<T> alloc = static_cast<Allocator_t<T>&>(*this);
		T *p = std::allocator_traits<Allocator_t<T>>::allocate(alloc, 1);
		try {
			new (p) T(std::forward<Args>(args)...);
		} catch (...) {
			std::allocator_traits<Allocator_t<T>>::deallocate(alloc, p, 1);
			throw;
		}
		return unique_ptr_type{p, UniqueDeleter{std::move(alloc)}};
	}

	/// Construct a `std::shared_ptr<T>` using per-call args.
	/// @param args Arguments forwarded to `T` constructor.
	/// @return `std::shared_ptr<T>` owning the newly-constructed object.
	template<class... Args>
	inline std::shared_ptr<T> mk_shared(Args&&... args) {
		Allocator_t<T> alloc = static_cast<Allocator_t<T>&>(*this);
		return std::allocate_shared<T>(alloc, std::forward<Args>(args)...);
	}

	/// Return a no-arg callable bound to this factory's make(args...).
	///
	/// Useful for APIs that accept a callable with signature `T*()`.
	/// @note The returned callable borrows `this`; the factory must
	///   outlive it.
	template<class... Args>
	inline auto bind_make(Args&&... args) {
		return [this, argsTuple = std::make_tuple(std::forward<Args>(args)...)]
				() {
			auto argsCopy = argsTuple;
			return std::apply([this](auto&&... callArgs) {
				return this->make(
						std::forward<decltype(callArgs)>(callArgs)...);
			}, std::move(argsCopy));
		};
	}

	/// Destroy object and release allocator-owned storage from `make()`.
	/// @param p Pointer returned by `make()` (nullptr is allowed).
	inline void destroy(T *p) noexcept {
		if (!p) { return; }
		Allocator_t<T> &alloc = static_cast<Allocator_t<T>&>(*this);
		p->~T();
		std::allocator_traits<Allocator_t<T>>::deallocate(alloc, p, 1);
	}
};

/// Factory to simplify constructing objects with an allocator and optional
/// stored (fixed) constructor arguments.
///
/// This class can be used in two modes:
/// - Default mode: construct `T{}` (if T is default-constructible).
/// - Tuple mode: store constructor arguments once and replay them in
///   `make()`, `mk_unique()`, and `mk_shared()`.
///
/// @tparam T The object type to construct.
/// @tparam Allocator_t Allocator template used for raw storage allocation.
/// @tparam CtorArgsTuple_t Tuple type storing constructor arguments for `T`.
///
/// @code
///   struct Item {
///  	int n;
///  	std::string name;
///  	Item(int x, std::string s) : n{x}, name{std::move(s)} {}
///   };
///
///   using ItemFactory_t = mul::DefaultFactory<
///  		Item, std::allocator, std::tuple<int, std::string>>;
///
///   ItemFactory_t fx{{7, "alpha"}};
///   Item *p = fx.make();
///   auto up = fx.mk_unique();
///   auto sp = fx.mk_shared();
///   fx.destroy(p);
/// @endcode
///
/// @code
///   std::pmr::monotonic_buffer_resource mr;
///
///   using ItemPmrFactory_t = mul::DefaultFactory<Item,
///  		std::pmr::polymorphic_allocator, std::tuple<int, std::string>>;
///
///   ItemPmrFactory_t fxPmr{{9, "beta"}, &mr};
///   Item *pp = fxPmr.make();
///   fxPmr.destroy(pp);
/// @endcode
template<typename T,
		template<typename> typename Allocator_t = std::allocator,
		typename CtorArgsTuple_t = std::tuple<>>
struct DefaultFactory : public Allocator_t<T> {
	/// Type alias for the value type produced by this factory.
	/// This can be used for template metaprogramming or SFINAE checks.
	using value_type = T;

	/// Tuple type that stores constructor arguments for `T`.
	using ctor_args_type = CtorArgsTuple_t;

	/// Inherit allocator constructors.
	using Allocator_t<T>::Allocator_t;

	/// Deleter for allocator-owned objects created by this factory.
	struct UniqueDeleter {
		Allocator_t<T> alloc_;

		explicit UniqueDeleter(Allocator_t<T> alloc) : alloc_(std::move(alloc))
		{}

		void operator()(T *p) noexcept {
			if (!p) { return; }
			p->~T();
			std::allocator_traits<Allocator_t<T>>::deallocate(alloc_, p, 1);
		}
	};

	/// Unique pointer type returned by mk_unique().
	using unique_ptr_type = std::unique_ptr<T, UniqueDeleter>;

	/// Construct factory with default-initialized constructor-args tuple.
	DefaultFactory() = default;

	/// Construct factory with stored constructor arguments.
	/// @param ctor_args Tuple of arguments to pass to `T(...)` in
	///   make/mk methods.
	explicit DefaultFactory(ctor_args_type ctor_args)
			: ctorArgs_(std::move(ctor_args))
	{}

	/// Construct factory with stored constructor args and allocator args.
	/// @param ctor_args Tuple of arguments to pass to `T(...)`.
	/// @param alloc_args Arguments forwarded to `Allocator_t<T>` constructor.
	template<class... AllocArgs>
		requires std::constructible_from<Allocator_t<T>, AllocArgs...>
	DefaultFactory(ctor_args_type ctor_args, AllocArgs&&... alloc_args)
			: Allocator_t<T>(std::forward<AllocArgs>(alloc_args)...),
			ctorArgs_(std::move(ctor_args))
	{}

	/// Allocate storage and construct one `T` using stored constructor args.
	/// @return Pointer to the newly-constructed object.
	inline T* make() {
		Allocator_t<T> &alloc = static_cast<Allocator_t<T>&>(*this);
		T *p = std::allocator_traits<Allocator_t<T>>::allocate(alloc, 1);
		try {
			std::apply([p](auto&&... args) {
						new (p) T(std::forward<decltype(args)>(args)...);
					}, ctorArgs_);
		} catch (...) {
			std::allocator_traits<Allocator_t<T>>::deallocate(alloc, p, 1);
			throw;
		}
		return p;
	}

	/// Construct a `std::unique_ptr<T>` using stored constructor args.
	/// @return `std::unique_ptr<T>` owning the newly-constructed object.
	inline unique_ptr_type mk_unique() {
		Allocator_t<T> alloc = static_cast<Allocator_t<T>&>(*this);
		T *p = std::allocator_traits<Allocator_t<T>>::allocate(alloc, 1);
		try {
			std::apply([p](auto&&... args) {
						new (p) T(std::forward<decltype(args)>(args)...);
					}, ctorArgs_);
		} catch (...) {
			std::allocator_traits<Allocator_t<T>>::deallocate(alloc, p, 1);
			throw;
		}
		return unique_ptr_type{p, UniqueDeleter{std::move(alloc)}};
	}

	/// Construct a `std::shared_ptr<T>` using stored constructor args.
	/// @return `std::shared_ptr<T>` owning the newly-constructed object.
	inline std::shared_ptr<T> mk_shared() {
		Allocator_t<T> alloc = static_cast<Allocator_t<T>&>(*this);
		return std::apply([&alloc](auto&&... args) {
					return std::allocate_shared<T>(alloc,
							std::forward<decltype(args)>(args)...);
				}, ctorArgs_);
	}

	/// Return a no-arg callable bound to this factory's make().
	///
	/// Useful for APIs that accept a callable with signature `T*()`.
	/// @note The returned callable borrows `this`; the factory must outlive it.
	inline auto bind_make() noexcept {
		return [this]() {
			return this->make();
		};
	}

	/// Destroy object and release allocator-owned storage from `make()`.
	/// @param p Pointer returned by `make()` (nullptr is allowed).
	inline void destroy(T *p) noexcept {
		if (!p) { return; }
		Allocator_t<T> &alloc = static_cast<Allocator_t<T>&>(*this);
		p->~T();
		std::allocator_traits<Allocator_t<T>>::deallocate(alloc, p, 1);
	}

private:
	/// Stored constructor arguments replayed by make/mk methods.
	ctor_args_type ctorArgs_{};
};

/// Alias helper for `DefaultFactory` with variadic constructor argument types.
///
/// Expands `CtorArgs...` into the tuple-based form used by DefaultFactory.
///
/// @code
///   using Fx_t = mul::DefaultFactoryWithArgs<MyType,
///  		std::allocator, int, std::string>;
///
///   Fx_t fx{{11, "demo"}};
///   MyType *p = fx.make();
///   auto up = fx.mk_unique();
///   auto sp = fx.mk_shared();
///   fx.destroy(p);
/// @endcode
template<typename T,
		template<typename> typename Allocator_t = std::allocator,
		typename... CtorArgs>
using DefaultFactoryWithArgs =
		DefaultFactory<T, Allocator_t, std::tuple<CtorArgs...>>;


namespace detail {

template<typename T>
inline T *singleton_default_create() {
	return new T{};
}

}

/// Lazy singleton holder with pluggable creation function.
///
/// The first call to `instance()` creates a process-lifetime object via
/// `create_fn()` and caches its pointer in a function-local static.
///
/// @tparam T Singleton object type.
/// @tparam create_fn Creation function returning `T*`.
/// @note `create_fn` is invoked once per `Singleton<T, create_fn>`
///   specialization. It should typically return a process-lifetime object.
///
/// @code
///   struct GlobalCfg {
///  	int level{1};
///   };
///
///   using GlobalCfgSingleton_t = mul::Singleton<GlobalCfg>;
///
///   GlobalCfgSingleton_t::instance()->level = 2;
///
///   struct Service {
///  	int port;
///  	std::string name;
///  	Service(int p, std::string n) : port{p}, name{std::move(n)} {}
///   };
///
///   inline Service *make_service_singleton() {
///  	return new Service(8080, "core");
///   }
///
///   using ServiceSingleton_t = mul::Singleton<Service,
///  		make_service_singleton>;
///
///   auto *svc = ServiceSingleton_t::instance();
/// @endcode
template<typename T, T* (create_fn)()=detail::singleton_default_create<T>>
struct Singleton {
	/// Return the singleton instance pointer.
	static inline T *instance() {
		static T *_inst = create_fn();
		return _inst;
	}

	using InstanceType = T;
};

/// Multiton holder keyed by tag type.
///
/// Each distinct `TagType` specialization has its own process-lifetime
/// instance. This is useful when multiple independent global instances of the
/// same `T` are needed.
///
/// @tparam T Object type.
/// @tparam TagType Type-level key to select an instance bucket.
/// @tparam create_fn Creation function returning `T*`.
/// @note `create_fn` is invoked once per specialization bucket
///   (`Multiton<T, TagType, create_fn>`). It should typically return a
///   process-lifetime object.
///
/// @code
///   struct TagA {};
///   struct TagB {};
///
///   using A_t = mul::Multiton<MyType, TagA>;
///   using B_t = mul::Multiton<MyType, TagB>;
///
///   auto *pa = A_t::instance();
///   auto *pb = B_t::instance();
///
///   struct SessionPool {
///  	int workers;
///  	std::string label;
///  	SessionPool(int w, std::string s)
///  			: workers{w}, label{std::move(s)} {}
///   };
///
///   inline SessionPool *make_pool() {
///  	return new SessionPool(4, "backend");
///   }
///
///   using PoolA_t = mul::Multiton<SessionPool, TagA, make_pool>;
///   using PoolB_t = mul::Multiton<SessionPool, TagB, make_pool>;
///
///   auto *poolA = PoolA_t::instance();
///   auto *poolB = PoolB_t::instance();
/// @endcode
template<typename T,
		typename TagType = std::integral_constant<int, 0>,
		T* (create_fn)()=detail::singleton_default_create<T>>
struct Multiton {
	static inline T *instance() {
		static T *_inst = create_fn();
		return _inst;
	}

	using InstanceType = T;
 	using Tag_t = TagType;
};

/// Value-tag alias for Multiton.
///
/// Supports non-type tags such as integers and structural literal types.
/// @note Inherits `Multiton` semantics: `create_fn` is invoked once per
///   underlying specialization bucket and should typically return a
///   process-lifetime object.
///
/// @code
///   using M1_t = mul::MultitonV<MyType, 5>;
///   using M2_t = mul::MultitonV<MyType, mul::StrLiteral{"TagA"}>;
/// @endcode
template<typename T, auto TagValue,
		T* (create_fn)()=detail::singleton_default_create<T>>
using MultitonV = Multiton< T,
		std::integral_constant<decltype(TagValue), TagValue>,
		create_fn>;

/// A special case of MultitonV using int values as tags.
/// E.g., `OrderedInst<T, 1>` and `OrderedInst<T, 2>` contain distinct instances
/// of `T`.
/// @note Inherits `Multiton` semantics: `create_fn` is invoked once per
///   `n` value bucket and should typically return a process-lifetime object.
template<typename T, int n=0,
		T* (create_fn)()=detail::singleton_default_create<T>>
using OrderedInst = Multiton<T, std::integral_constant<int, n>, create_fn>;


/// Singleton holder with explicit one-time initialization arguments.
///
/// Call `init(args...)` once to create the singleton instance. Subsequent
/// calls to `init(...)` return the same pointer and ignore new arguments.
///
/// For custom allocation or construction policies, use `init_with(...)` with
/// a creator callable, or `init_from_factory(...)` with a factory exposing
/// `make(...) -> T*`.
///
/// @tparam T Singleton object type.
///
/// @code
///   struct SingleType {
///  	int n;
///  	std::string s;
///  	SingleType(int x, std::string v) : n{x}, s{std::move(v)} {}
///   };
///
///   auto *p = mul::InitSingleton<SingleType>::init(5, "abc");
///   auto *q = mul::InitSingleton<SingleType>::instance();
/// @endcode
template<typename T>
class InitSingleton {
	inline static std::once_flag s_onceFlag_;
	inline static T *s_inst_ = nullptr;

public:
	template<class... Args>
	static T *init(Args&&... args) {
		auto argsTuple = std::make_tuple(std::forward<Args>(args)...);
		std::call_once(s_onceFlag_,
				[argsTuple = std::move(argsTuple)]() mutable {
			s_inst_ = std::apply([](auto&&... a) {
				return new T(std::forward<decltype(a)>(a)...);
			}, std::move(argsTuple));
		});
		return s_inst_;
	}

	/// Initialize singleton with a custom creator callable.
	///
	/// Behaves like `init()` but constructs via `create_fn(args...)` instead of
	/// `new T(args...)`.
	///
	/// @tparam CreateFn Callable type returning a pointer convertible to `T*`.
	/// @param create_fn Creator invoked once on the first successful call.
	/// @param args Arguments forwarded to `create_fn`.
	/// @return Pointer to the singleton instance.
	template<class CreateFn, class... Args>
		requires std::invocable<CreateFn&&, Args&&...> &&
				std::convertible_to<
						std::invoke_result_t<CreateFn&&, Args&&...>, T*>
	static T *init_with(CreateFn&& create_fn, Args&&... args) {
		auto createFn = std::forward<CreateFn>(create_fn);
		auto argsTuple = std::make_tuple(std::forward<Args>(args)...);
		std::call_once(s_onceFlag_,
				[createFn = std::move(createFn),
				argsTuple = std::move(argsTuple)]() mutable {
			s_inst_ = std::apply([&createFn](auto&&... a) {
				return std::invoke(std::move(createFn),
						std::forward<decltype(a)>(a)...);
			}, std::move(argsTuple));
		});
		return s_inst_;
	}

	/// Initialize singleton using a factory's `make()` method.
	///
	/// Equivalent to invoking `init_with(...)` with a closure that forwards
	/// to `factory.make(...)`.
	///
	/// @tparam Factory Factory type exposing `make(Args...)` whose result is
	///   convertible to `T*`.
	/// @param factory Factory copied or moved into the one-time init closure.
	/// @param args Arguments forwarded to `factory.make(...)`.
	/// @return Pointer to the singleton instance.
	template<class Factory, class... Args>
		requires requires (Factory&& factory, Args&&... a) {
			{ std::forward<Factory>(factory).make(std::forward<Args>(a)...) }
					-> std::convertible_to<T*>;
		}
	static T *init_from_factory(Factory&& factory, Args&&... args) {
		return init_with(
				[factory = std::forward<Factory>(factory)](auto&&... a) mutable
						-> T*
				{
					return factory.make(std::forward<decltype(a)>(a)...);
				}, std::forward<Args>(args)...);
	}

	static inline T *instance() {
		return s_inst_;
	}

	using InstanceType = T;
};

/// Init-capable multiton keyed by tag type.
///
/// Each distinct `TagType` specialization has one independently initialized
/// process-lifetime instance.
///
/// For custom allocation or construction policies, use `init_with(...)` with
/// a creator callable, or `init_from_factory(...)` with a factory exposing
/// `make(...) -> T*`.
///
/// @tparam T Object type.
/// @tparam TagType Type-level key to select an instance bucket.
///
/// @code
///   struct TagA {};
///   struct TagB {};
///
///   auto *pa = mul::InitMultiton<MyType, TagA>::init(1, "a");
///   auto *pb = mul::InitMultiton<MyType, TagB>::init(2, "b");
/// @endcode
template<typename T,
		typename TagType = std::integral_constant<int, 0>>
class InitMultiton {
	inline static std::once_flag s_onceFlag_;
	inline static T *s_inst_ = nullptr;

public:
	template<class... Args>
	static T *init(Args&&... args) {
		auto argsTuple = std::make_tuple(std::forward<Args>(args)...);
		std::call_once(s_onceFlag_,
				[argsTuple = std::move(argsTuple)]() mutable {
			s_inst_ = std::apply([](auto&&... a) {
				return new T(std::forward<decltype(a)>(a)...);
			}, std::move(argsTuple));
		});
		return s_inst_;
	}

	/// Initialize multiton bucket with a custom creator callable.
	///
	/// Behaves like `init()` but constructs via `create_fn(args...)` instead of
	/// `new T(args...)`.
	///
	/// @tparam CreateFn Callable type returning a pointer convertible to `T*`.
	/// @param create_fn Creator invoked once for this `TagType` bucket.
	/// @param args Arguments forwarded to `create_fn`.
	/// @return Pointer to the bucket instance.
	template<class CreateFn, class... Args>
		requires std::invocable<CreateFn&&, Args&&...> &&
				std::convertible_to<
						std::invoke_result_t<CreateFn&&, Args&&...>, T*>
	static T *init_with(CreateFn&& create_fn, Args&&... args) {
		auto createFn = std::forward<CreateFn>(create_fn);
		auto argsTuple = std::make_tuple(std::forward<Args>(args)...);
		std::call_once(s_onceFlag_,
				[createFn = std::move(createFn),
				argsTuple = std::move(argsTuple)]() mutable {
			s_inst_ = std::apply([&createFn](auto&&... a) {
				return std::invoke(std::move(createFn),
						std::forward<decltype(a)>(a)...);
			}, std::move(argsTuple));
		});
		return s_inst_;
	}

	/// Initialize multiton bucket using a factory's `make()` method.
	///
	/// Equivalent to invoking `init_with(...)` with a closure that forwards
	/// to `factory.make(...)`.
	///
	/// @tparam Factory Factory type exposing `make(Args...)` whose result is
	///   convertible to `T*`.
	/// @param factory Factory copied or moved into the one-time init closure.
	/// @param args Arguments forwarded to `factory.make(...)`.
	/// @return Pointer to the bucket instance.
	template<class Factory, class... Args>
		requires requires (Factory&& factory, Args&&... a) {
			{ std::forward<Factory>(factory).make(std::forward<Args>(a)...) }
					-> std::convertible_to<T*>;
		}
	static T *init_from_factory(Factory&& factory, Args&&... args) {
		return init_with(
				[factory = std::forward<Factory>(factory)](auto&&... a) mutable
						-> T*
				{
					return factory.make(std::forward<decltype(a)>(a)...);
				}, std::forward<Args>(args)...);
	}

	static inline T *instance() {
		return s_inst_;
	}

	using InstanceType = T;
	using Tag_t = TagType;
};

/// Value-tag alias for InitMultiton.
template<typename T, auto TagValue>
using InitMultitonV = InitMultiton<T,
		std::integral_constant<decltype(TagValue), TagValue>>;


#if 0
/// Memory allocator that uses C++ standard new/delete.
struct TypeAlloc {
	//TypeAlloc() = default;

	template<typename T, class ... Types>
	inline T *alloc(Types&& ... args) {
		return new T(std::forward<Types>(args)...);
	}

	template<typename T>
	inline void free(T *p) { delete p; }
};

/// Memory allocator that uses C++ standard new/delete.
template<typename T>
struct StdAlloc {
	//StdAlloc() = default;

	template<class ... Types>
	inline T *alloc(Types&& ... args) {
		return new T(std::forward<Types>(args)...);
	}

	inline void free(T *p) { delete p; }
};
#endif

/// Input range wrapper for a C null-terminated string.
///
/// This range does not precompute length (unlike creating string_view from
/// dynamic C strings), so it can start iterating immediately and detect end
/// by checking for '\0' during traversal.
///
/// Preconditions:
/// - pointer must be non-null
/// - data must contain a terminating '\0'
///
/// Notes:
/// - models std::ranges::input_range (single-pass oriented)
/// - not a sized_range; end is sentinel-based
///
/// Example (read-only):
/// @code
/// const char *s = "hello";
/// mul::KNtsCharInputRng r{s};
/// for (char ch : r) {
/// 	// use ch
/// }
/// @endcode
///
/// Example (mutable):
/// @code
/// char s[] = "hello";
/// mul::CNtsCharInputRng r{s};
/// for (char &ch : r) {
/// 	if (ch == 'e') {
/// 		ch = 'E';
/// 	}
/// }
/// // s is now "hEllo"
/// @endcode
template <typename Val_t = char>
class CNtsInputRng {
	Val_t *s_;

public:
	using value_type = std::remove_cv_t<Val_t>;

	class sentinel;

	class iterator {
		Val_t *cur_;

	public:
		using iterator_concept = std::input_iterator_tag;
		using iterator_category = std::input_iterator_tag;
		using value_type = std::remove_cv_t<Val_t>;
		using difference_type = std::ptrdiff_t;
		using reference = Val_t &;

		explicit iterator(Val_t *p) : cur_(p) {}

		reference operator*() const {
			assert(cur_ != nullptr);
			return *cur_;
		}

		iterator &operator++() {
			assert(cur_ != nullptr);
			++cur_;
			return *this;
		}

		void operator++(int) {
			++(*this);
		}

		friend bool operator==(const iterator &it, const sentinel &) {
			assert(it.cur_ != nullptr);
			return *it.cur_ == static_cast<Val_t>(0);
		}

		friend bool operator!=(const iterator &it, const sentinel &s) {
			return !(it == s);
		}
	};

	class sentinel {};

	explicit CNtsInputRng(Val_t *s) : s_(s) {
		assert(s_ != nullptr);
	}

	[[nodiscard]] iterator begin() const {
		return iterator{s_};
	}

	[[nodiscard]] sentinel end() const {
		return sentinel{};
	}

	[[nodiscard]] static constexpr bool is_mutable() noexcept {
		return !std::is_const_v<Val_t>;
	}
};

// CNtsInputRng meets std::ranges::input_range requirements, so it can be used
// in range-based for loops and with range algorithms.
static_assert(std::ranges::input_range<CNtsInputRng<char>>);
static_assert(std::ranges::input_range<CNtsInputRng<const char>>);

using CNtsCharInputRng = CNtsInputRng<char>;

using KNtsCharInputRng = CNtsInputRng<const char>;

using CNtsUnCharInputRng = CNtsInputRng<unsigned char>;

using KNtsUnCharInputRng = CNtsInputRng<const unsigned char>;

// String enhancements. {

template<std::integral T>
inline std::string to_str(T x)
{
	return std::to_string(x);
}

template<std::floating_point T>
inline std::string to_str(T x)
{
	return std::to_string(x);
}

template<Enum_c T>
inline std::string to_str(T x)
{
	using U_t = std::underlying_type_t<T>;
	return std::to_string(static_cast<U_t>(x));
}

inline std::string to_str(const std::string &s)
{
	return s;
}

inline std::string to_str(std::string_view sv)
{
	return std::string{sv};
}

inline std::string to_str(char c)
{
	return std::string{c};
}

inline std::string to_str(unsigned char c)
{
	return std::string{(char)c};
}

inline std::string to_str(const char *s)
{
	if (s) {
		return std::string{s};
	}
	return std::string{"(null)"};
}

inline std::string to_str(char *s)
{
	return to_str(static_cast<const char*>(s));
}

template<size_t N>
inline std::string to_str(const StrLiteral<N> &s)
{
	return std::string{s.c_str()};
}

/// Security note:
/// - This serializes raw addresses. Do not expose this output to untrusted
///   clients/log sinks where address disclosure is sensitive.
inline std::string to_str(const void *p)
{
	std::stringstream ss;
	ss << p;
	return ss.str();
}

template<typename T>
inline std::string to_str(T *p)
{
	return to_str(static_cast<const void*>(p));
}

// We need both to_str(const void *p) and to_str(void *p).
// When passing a non-const pointer, C++ overload resolution will bypass the
// to_str(const void*) overload because matching `void*` into the generic
// `template<typename T> to_str(T x)` provides a mathematically Exact Match
// holding 0 conversions, effectively "stealing" the overload from the
// `const void*` variant which requires an implicit CV-qualifier conversion.
/// Security note:
/// - Same address-disclosure caveat as `to_str(const void*)`.
inline std::string to_str(void *p)
{
	std::stringstream ss;
	ss << p;
	return ss.str();
}

/// @brief Concatenates multiple arguments into a single string.
/// @tparam ...Types The types of the arguments.
/// @param ...args The arguments to concatenate.
/// @return A string of all arguments concatenated.
template<class... Types>
inline std::string concat2str(Types&&... args)
{
	std::string res;
	(res.append(mul::to_str(std::forward<Types>(args))), ...);
	return res;
}


// }

}  // namespace mul

#endif  // MUL_BASE_SUGAR_HPP_
