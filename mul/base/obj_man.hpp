/**
@file obj_man.hpp

@ingroup mulBase

*/

#ifndef MUL_BASE_OBJ_MAN_HPP_
#define MUL_BASE_OBJ_MAN_HPP_

#include <any>
#include <atomic>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <ostream>
#include <string>

#include "mul/base/_int/log.hpp"
#include "mul/base/arr_cntrs.hpp"
#include "mul/base/defs.hpp"
#include "mul/base/o2s.hpp"
#include "mul/base/obj/idable.hpp"
#include "mul/base/obj/inspectable.hpp"
#include "mul/base/sugar.hpp"

namespace mul {

// Object management
namespace om {

/*
template<typename T>
concept HasClsUid_c = requires(T x) {
	typename T::uid_t;
	// Maybe we should/could write this contraint differently?
	{x.uid()} -> IsAnyOf_c<typename T::uid_t, const typename T::uid_t &>;
	{x.cls_name()} -> std::same_as<const char *>;
};

// cls_name(): classifier name.
template<HasClsUid_c ObjId_t>
std::ostream &operator << (std::ostream &os, const ObjId_t &ox) {
	os << '{';
	o2s::kv_quoted(os, "cls", ox.cls_name()) << ",";
	o2s::kv_quoted(os, "uid", ox.uid()) << ",";
	o2s::kv_quoted(os, "obj", (const void*)&ox) << "}";
	return os;
}
*/

/*
template<HasUid_c T>
std::ostream &operator << (std::ostream &os, const T &ox) {
	os << '{';
	o2s::kv_quoted(os, "uid", ox.uid()) << ",";
	o2s::kv_quoted(os, "obj", (const void*)&ox) << "}";
	return os;
}
*/

template<HasUid_c ObjId_t>
struct OpObserver {
	virtual ~OpObserver() = default;

	virtual void on_added(const ObjId_t &obj)
	{}

	virtual void on_add_err(const ObjId_t &obj, const std::string &errMsg)
	{}

	virtual void on_rmved(const ObjId_t &obj)
	{}

	virtual void on_rmv_err(typename ObjId_t::uid_t id,
			const std::string &errMsg)
	{}

	/// Invoked after objects were transferred out of an om::Store.
	/// Note: after that, the observer will no longer be used for that store.
	/// @cnt: number of objects transferred
	/// @oldCnt: number of objects that were in the store.
	virtual void on_transferred(size_t cnt, size_t oldCnt)
	{}
};

namespace _priv {

inline constexpr const char *arObsvrOpNames[] = {
		"added", "add_err", "removed", "rmv_err", "transferred"
};
}

enum class ObsvrOpIdx {
	added = 0,
	addErr,
	rmved,
	rmvErr,
	transfd
};

template<HasUid_c ObjId_t>
struct OpCntObsvr : public OpObserver<ObjId_t> {

	mul::ArrCntrs<std::atomic<uint64_t>,
			sizeof(_priv::arObsvrOpNames)/sizeof(char*),
			const char*, _priv::arObsvrOpNames, ObsvrOpIdx> cnts_;

	virtual ~OpCntObsvr() = default;

	void on_added(const ObjId_t &obj) noexcept override {
		cnts_.inc(ObsvrOpIdx::added);
	}

	void on_add_err(const ObjId_t &obj, const std::string &errMsg)
			noexcept override {
		cnts_.inc(ObsvrOpIdx::addErr);
	}

	void on_rmved(const ObjId_t &obj) noexcept override {
		cnts_.inc(ObsvrOpIdx::rmved);
	}

	void on_rmv_err(typename ObjId_t::uid_t id, const std::string &errMsg)
			noexcept override {
		cnts_.inc(ObsvrOpIdx::rmvErr);
	}

	void on_transferred(size_t cnt, size_t oldCnt) noexcept override {
		cnts_.add(ObsvrOpIdx::transfd, cnt);
	}
};

template<HasUid_c ObjId_t>
struct Store : public Inspectable {
	virtual ~Store() = default;

	/// @param oa: to be added; pointer ownership not transferred;
	///   oa must be valid during the lifetime of the Store object.
	/// @param err: may be set if fails to add object.
	/// @return true if successfully added; false otherwise.
	virtual bool add(ObjId_t *oa, ARG_OUT std::string &err) = 0;

	/// Remove object matching the given id, if exists.
	/// @return pointer to the obj removed; nullptr otherwise
	///   and err shall be set to an error message.
	virtual ObjId_t *rmv(typename ObjId_t::uid_t id,
			ARG_OUT std::string &err) = 0;

	/// @return object of the given id if found, nullptr otherwise.
	virtual ObjId_t *find(typename ObjId_t::uid_t id) const = 0;

	/// Return true if there is an object of the given id.
	virtual bool has(typename ObjId_t::uid_t id) const = 0;

	/// Transfer all objects to another store -- i.e., remove from
	/// this store and add to the destination store.
	/// @param dst: destination store to transfer objects to.
	/// @param obs: observer to invoke on add operation(s) if not null;
	///   may be null.
	/// @return: number of object(s) transferred.
	virtual size_t transfer(Store &dst, OpObserver<ObjId_t> *obs) = 0;

	/// @return: the number of objects in the store.
	virtual size_t size() const = 0;

	virtual void on_each(std::function<void(ObjId_t *pObj)> &&fn) = 0;

	virtual void on_each(std::function<bool(ObjId_t *pObj)> &&fn) = 0;
};

template<HasUid_c ObjId_t,
		template<class,class...> class Map_t = std::map>
class MapStore : public Store<ObjId_t> {
	Map_t<typename ObjId_t::uid_t, ObjId_t*> objs_;  // Pointer not owned.

public:
	using Obj_t = ObjId_t;
	using uid_t = typename ObjId_t::uid_t;

	explicit MapStore() noexcept = default;

	virtual ~MapStore() = default;

	std::ostream &describe(std::ostream &os) const override
	{
		os << "Obj store using a map, type "
				<< typeid(MapStore<ObjId_t, Map_t>).name();
		return os;
	}

	std::ostream &inspect(std::ostream &os, const std::string &pfx = "") const
		override
	{
		os << pfx << "[\n";
		{
			for (const auto &x : objs_) {
				os << pfx << Inspectable::indent();
				os << x.second << ",\n";
			}
		}
		os << pfx << "]";
		return os;
	}

	bool add(ObjId_t *oa, ARG_OUT std::string &err) final
	{
		if (oa) {
			auto const it = objs_.find(oa->uid());
			if (it != objs_.end()) {
				err = concat2str("obj of given id already exists: ",
						oa->uid(), '/', (const void*)oa);
				return false;
			}
			auto rslt = objs_.insert( std::make_pair(oa->uid(), oa) );
			if (rslt.first == objs_.end()) {
				err = concat2str(
						"failed to insert obj into map, id=", oa->uid());
				return false;
			} else {
				return true;
			}
		} else {
			err = "null obj";
			return false;
		}
	}

	ObjId_t *rmv(uid_t id, ARG_OUT std::string &err) final
	{
		auto it = objs_.find(id);
		if (it != objs_.end()) {
			auto px = it->second;
			objs_.erase(it);
			return px;
		}
		err = "no obj with the given id";
		return nullptr;
	}

	inline ObjId_t *find(uid_t id) const noexcept final {
		auto it = objs_.find(id);
		if (it != objs_.end()) {
			return it->second;
		}
		return nullptr;
	}

	inline bool has(uid_t id) const final {
		return objs_.find(id) != objs_.end();
	}

	/// Transfer all objects in the store to another store, optionally
	/// invoke observer action(s) on add operation(s).
	size_t transfer(Store<ObjId_t> &dst, OpObserver<ObjId_t> *obs) final
	{
		std::string err;
		size_t errCnt{0};
		if (obs) {
			for (auto &x : objs_) {
				if (dst.add(x.second, err)) {
					obs->on_added(*x.second);
				} else {  // Should never happen.
					obs->on_add_err(*x.second, err);
					++errCnt;
				}
			}
		} else {
			for (auto &x : objs_) {
				if (!dst.add(x.second, err)) {
					++errCnt;
				}
			}
		}

		size_t cnt = objs_.size() - errCnt;
		objs_.clear();
		return cnt;
	}

	size_t size() const noexcept final {
		return objs_.size();
	}

	void on_each(std::function<void(ObjId_t *pObj)> &&fn) final {
		for (auto &[k, v] : objs_) {
			fn(v);
		}
	}

	void on_each(std::function<bool(ObjId_t *pObj)> &&fn) final {
		for (auto &[k, v] : objs_) {
			if (!fn(v)) { break; }
		}
	}
};

template<HasUid_c ObjId_t>
class Print2OsObsrv : public om::OpObserver<ObjId_t> {
	const std::string tag_;
	std::ostream &os_;

public:
	Print2OsObsrv(std::ostream &os = std::cout, const std::string &tag = "om")
		noexcept : tag_(tag), os_(os)
	{}

	virtual ~Print2OsObsrv() = default;

	void on_added(const ObjId_t &obj) final
	{
		os_ << tag_ << ": added" << ": uid=" << obj.uid() << ", obj="
				<< (const void*)&obj << std::endl;
	}

	void on_rmved(const ObjId_t &obj) final
	{
		os_ << tag_ << ": removed" << ": uid=" << obj.uid() << ", obj="
				<< (const void*)&obj << std::endl;
	}

	void on_add_err(const ObjId_t &obj, const std::string &errMsg) final
	{
		os_ << tag_ << ": failed to add" << ": uid=" << obj.uid()
				<< ", obj=" << (const void*)&obj
				<< "; error: " << errMsg << std::endl;
	}

	void on_rmv_err(typename ObjId_t::uid_t id,
			const std::string &errMsg) final
	{
		os_ << tag_ << ": failed to remove: uid='" << id
				<< "', error: " << errMsg << std::endl;
	}

	void on_transferred(size_t cnt, size_t oldCnt) final
	{
		if (cnt != 0) {
			if (cnt == oldCnt) {
				os_ << tag_ << ": all " << cnt
						<< " objects have been transferred";
			} else {
				os_ << tag_ << ": " << cnt << " out of " << oldCnt
						<< " objects have been transferred";
			}
		} else {
			os_ << tag_ << ": transfer action with no-object in store";
		}
		os_ << std::endl;
	}
};

}  // namespace om


template<HasUid_c ObjWithId_t>
class ObjMan : public Inspectable {

	mutable std::mutex mtx_;

	std::shared_ptr<om::Store<ObjWithId_t>> store_ XLOCK_BY(mtx_);
	std::shared_ptr<om::OpObserver<ObjWithId_t>> obsvr_ XLOCK_BY(mtx_);

public:
	using Obj_t = ObjWithId_t;
	using Store_t = om::Store<Obj_t>;
	using Observer_t = om::OpObserver<Obj_t>;

	ObjMan(std::shared_ptr<om::Store<Obj_t>> store,
			std::shared_ptr<om::OpObserver<Obj_t>> obsvr) noexcept
		: store_{store}, obsvr_{obsvr}
	{}

	ObjMan(): store_{std::make_shared<om::MapStore<Obj_t>>()},
			obsvr_{std::make_shared<om::OpCntObsvr<Obj_t>>()}
	{}

	/// Transfer all existing objects to the given store.
	/// @store: new obj store to use.
	///	@obsvr: observer to invoke on operations; may be null.
	/// @return: number of object(s) transferred.
	size_t transfer(om::Store<Obj_t> &store, om::OpObserver<Obj_t> *obsvr)
		EXCL_LOCK(mtx_)
	{
		if (!store) {
			return 0;
		}

		std::lock_guard lk{mtx_};
		return store_->transfer(store, obsvr);
	}

	virtual ~ObjMan() = default;

	std::ostream &describe(std::ostream &os) const override
	{
		os << "Obj Manager";
		return os;
	}

	std::ostream &inspect(std::ostream &os, const std::string &pfx = "") const
		override EXCL_LOCK(mtx_)
	{
		os << pfx << "{\n";
		os << pfx << Inspectable::indent();
		o2s::key_quoted(os, "objects");
		std::lock_guard lk{mtx_};
		store_->inspect(os, pfx + Inspectable::indent())
				<< "\n" << pfx << "}";
		return os;
	}

	void set_obsvr(std::shared_ptr<om::OpObserver<Obj_t>> obsvr)
		EXCL_LOCK(mtx_)
	{
		std::lock_guard lk{mtx_};
		obsvr_ = obsvr;
	}

	std::shared_ptr<om::OpObserver<Obj_t>> get_obsvr() EXCL_LOCK(mtx_) {
		std::lock_guard lk{mtx_};
		return obsvr_;
	}


	/// Add the given object into store.
	/// @param oa: to be added; pointer ownership not transferred;
	///   oa must be valid during the lifetime of the Store object.
	/// @return true if successfully added; false otherwise.
	bool add(Obj_t *oa) EXCL_LOCK(mtx_)
	{
		if (oa) {
			std::string err;
			std::lock_guard lk{mtx_};
			if (!store_->add(oa, err)) {
				_MLOG_ERR( () << "ObjMan::add() error: failed for "
						<< oa->cls_name() << "-" << oa->uid()
						<< '/' << (const void*)&oa );
				obsvr_->on_add_err(*oa, err);
			} else {
				obsvr_->on_added(*oa);
				return true;
			}
		} else {
			_MLOG_ERR( () << "ObjMan::add() error: obj null" );
		}
		return false;
	}

	/// Remove object matching the given id, if exists.
	/// @return pointer to the obj removed; nullptr otherwise
	///   and err shall be set to an error message.
	Obj_t *rmv(uid_t id) EXCL_LOCK(mtx_)
	{
		std::string err;
		std::lock_guard lk{mtx_};
		auto *r = store_->rmv(id, err);
		if (r != nullptr) {
			obsvr_->on_rmved(*r);
		} else {
			obsvr_->on_rmv_err(id, err);
		}
		return r;
	}

	/// @return object of the given id if found, nullptr otherwise.
	/// Safety warning: the returned object may be out of life span after this;
	/// use ObjMan::on_found() if there is anything that needs to be
	/// done with it.
	inline const Obj_t *find(uid_t id) const EXCL_LOCK(mtx_) {
		std::lock_guard lk{mtx_};
		return store_->find(id);
	}

	/// Return true if there is an object of the given id.
	inline bool has(uid_t id) const  EXCL_LOCK(mtx_) {
		std::lock_guard lk{mtx_};
		return store_->has(id);
	}

	/// @return: the number of objects being managed.
	inline size_t size() const {
		std::lock_guard lk{mtx_};
		return store_->size();
	}

	template<std::invocable<Obj_t*> Fn_t>
	bool on_found(uid_t oid, Fn_t &&fn) EXCL_LOCK(mtx_)
	{
		std::lock_guard lk{mtx_};
		auto *px = store_->find(oid);
		if (px) {
			fn(px);
			return true;
		}
		return false;
	}

	template<std::invocable<Obj_t*> Fn_t>
	std::any on_found_do_rtn(uid_t oid, Fn_t &&fn) EXCL_LOCK(mtx_)
	{
		std::lock_guard lk{mtx_};
		auto *px = store_->find(oid);
		if (px) { return {fn(px)}; }
		return {};
	}

	template<std::invocable<Obj_t*> Fn_t>
	void on_each(Fn_t &&fn) EXCL_LOCK(mtx_)
	{
		std::lock_guard lk{mtx_};
		store_->on_each(fn);
	}

	template<std::invocable<Store_t*> Fn_t>
	void on_store(Fn_t &&fn) EXCL_LOCK(mtx_)
	{
		std::lock_guard lk{mtx_};
		fn(store_.get());
	}

	template<std::invocable<Store_t*> Fn_t>
	std::invoke_result<Fn_t, Store_t*>::type on_store_do_rtn(Fn_t &&fn)
		EXCL_LOCK(mtx_)
	{
		std::lock_guard lk{mtx_};
		return fn(store_.get());
	}

	NO_COPY_ASSIGN_MV(ObjMan);
};

namespace om {

/// Base class for defining classes that will register with the global object
/// manager.
template<class OuterCls, class ID_t, class ObjManInst_t=Singleton<ObjMan<ID_t>>>
class AutoRegister {
	using This_t = AutoRegister<OuterCls, ID_t, ObjManInst_t>;

	// Calculate offset of this AutoRegister base within OuterCls
	static std::ptrdiff_t calc_this_offset() {
		alignas(OuterCls) char buf[sizeof(OuterCls)];
		OuterCls *fake = reinterpret_cast<OuterCls*>(buf);
		This_t *base = static_cast<This_t*>(fake);
		return reinterpret_cast<char*>(base) - reinterpret_cast<char*>(fake);
	}

	// Calculate offset of ID_t base within OuterCls
	static std::ptrdiff_t calc_id_offset() {
		alignas(OuterCls) char buf[sizeof(OuterCls)];
		OuterCls *fake = reinterpret_cast<OuterCls*>(buf);
		ID_t *base = static_cast<ID_t*>(fake);
		return reinterpret_cast<char*>(base) - reinterpret_cast<char*>(fake);
	}

	inline static const std::ptrdiff_t thisOffset_ = calc_this_offset();
	inline static const std::ptrdiff_t idOffset_ = calc_id_offset();

	inline constexpr OuterCls *outer() {
		return reinterpret_cast<OuterCls*>(
				reinterpret_cast<char*>(this) - thisOffset_);
	}

	inline constexpr const OuterCls *outer() const {
		return reinterpret_cast<const OuterCls*>(
				reinterpret_cast<const char*>(this) - thisOffset_);
	}

	inline constexpr ID_t *id_obj() {
		return (ID_t *)outer();
	}

protected:

	AutoRegister() {
		/*std::cout << (void*)this << " -> " << id_obj()->uid()
				<< ", " << outer()
				<< ": " << id_obj() << ", "  << "\n";
		// (void*)ObjManInst_t::instance()
		*/
		ObjManInst_t::instance()->add(id_obj());
	}

	~AutoRegister() {
		unregister();
	}

	AutoRegister(const AutoRegister &) noexcept : AutoRegister() {}

	/*AutoRegister(AutoRegister &&) noexcept : AutoRegister() {}
	*/

public:
	using ObjId_t  = ID_t;
	using ObjMan_t = typename ObjManInst_t::InstanceType;

	inline void unregister() {
		ObjManInst_t::instance()->rmv(id_obj()->uid());
	}

	static ObjMan_t *objman_inst() {
		return ObjManInst_t::instance();
	}

	static OuterCls *id2outer(ID_t *px) {
		return reinterpret_cast<OuterCls*>(
				reinterpret_cast<char*>(px) - idOffset_);
	}

	static const OuterCls *id2outer(const ID_t *px) {
		return reinterpret_cast<const OuterCls*>(
				reinterpret_cast<const char*>(px) - idOffset_);
	}
};

/// Wrap class Target_t into a class that will register with the global object
/// manager. The resulted class can be used (almost?) exactly like Target_t.
template<Class_c Target_t, class ID_t,
	class ObjManInst_t=Singleton<ObjMan<ID_t>>>
struct RegisterWrap : public Target_t, public ID_t,
	public AutoRegister<RegisterWrap<Target_t, ID_t, ObjManInst_t>, ID_t,
		ObjManInst_t>
{
	using Target_t::Target_t;
};

}  // namespace om

}  // namespace mul

#endif  // MUL_BASE_OBJ_MAN_HPP_
