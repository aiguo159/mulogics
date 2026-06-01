/**
@file error.hpp

@brief Error representation and category-aware error details.

Provides:
- `ErrDetails`: polymorphic interface for category/message payload.
- `Error`: error code wrapper with optional static-global or heap-allocated
   details.
- `ColoError`: co-located details variant for zero extra allocation.
- Enum-based helpers/macros for category-aware typed error codes.
- ErrDetails types with string messages, support both C-style and C++-style
  strings and both static and dynamic allocation.

@ingroup mulBase

*/

#ifndef MUL_BASE_ERROR_HPP_
#define MUL_BASE_ERROR_HPP_

#include <compare>
#include <functional>
#include <memory>
#include <ostream>
#include <string>

#include "mul/base/annotations.h"
#include "mul/base/defs.hpp"

namespace mul {

namespace kn {
inline constexpr const GLOBAL_INV int noErr = 0;
}

namespace kcs {
inline constexpr const GLOBAL_INV char *psNone = "none";
inline constexpr const GLOBAL_INV char *psUnknownErr = "Unknown error";
}

/// Base class for category identity. Used for O(1) pointer comparison.
/// This is an empty marker type - identity is determined by address.
struct ErrCategoryId {
protected:
	ErrCategoryId() = default;
	~ErrCategoryId() = default;
};

struct ErrDetails {
	/// A default constructor must be provided.
	ErrDetails() = default;

	/// Return a C-str of error category.
	virtual PTR_PERM const char *e_cat() const noexcept = 0;

	/// Return a pointer to the category singleton for O(1) comparison.
	/// Default returns nullptr which falls back to string comparison.
	/// Subclasses using ErrCategory<> should override this to return
	/// the singleton pointer for efficient category comparison.
	virtual PTR_PERM const ErrCategoryId *category_id() const noexcept {
		return nullptr;
	}

	/// Output the error message for the given error code to an ostream.
	/// Default implementation calls message() and outputs the result.
	/// Subclasses can override for more efficient streaming (e.g., avoiding
	/// temporary string allocation).
	/// Used by Error::out2os().
	/// @param os The output stream to write to.
	/// @param ec The error code for which the message is requested.
	/// @return The output stream for chaining.
	virtual std::ostream& stream_to(std::ostream &os, int ec) const {
		os << message(ec);
		return os;
	}

	/// Return a std::string message for the given error code ec.
	/// Subclasses must implement this. For types that cache C-strings,
	/// this can simply wrap the cached string. For types like StdEcDetails
	/// that generate messages on-demand, this generates and returns the string.
	/// @param ec The error code for which the message is requested.
	/// @return A std::string containing the error message.
	virtual std::string message(int ec) const = 0;

	/// Return a C-str of error message for the given error code ec, or nullptr.
	/// Default returns nullptr. Subclasses that maintain a cached/permanent
	/// C-string (like CerrnoErrDetails with its char buffer) should override
	/// this to return the cached string. Types that generate messages on-demand
	/// (like StdEcDetails) should leave this returning nullptr.
	/// @note Callers must handle nullptr - use message() or stream_to() if a
	///   string is always needed.
	virtual PTR_LIFETIME_BOUND const char *e_mssg_or_null(int ec) const noexcept
	{
		(void)ec;
		return nullptr;
	}

	/// A subclass of ErrDetails must provide this method to delete itself.
	virtual void del_self() noexcept = 0;

	/// A subclass of ErrDetails must provide this method to clone itself
	/// -- needed when copying Error objects.
	[[nodiscard]] virtual PTR_OWNER_XFR ErrDetails *clone() = 0;

protected:
	// Make destructor protected so it can't be deleted directly.
	virtual ~ErrDetails() = default;
};

/// Derived class of ErrDetails.
template<class T>
concept ErrDetails_c = std::is_base_of_v<ErrDetails, T>;

// ============================================================================
// ErrDetails Type Traits
// ============================================================================

/// Trait to indicate whether an ErrDetails type can be embedded (co-located)
/// in a ColoError. Types that should only exist as static singletons or
/// require special allocation should specialize this to false_type.
///
/// By default, ErrDetails types are assumed to be colocatable if they are
/// default-constructible. Specialize this trait to explicitly disable.
///
/// @code
///   // Disable co-location for a singleton-only type:
///   template<>
///   struct is_colocatable_err_details<MySingletonDetails> : std::false_type
///   {};
/// @endcode
template<typename T>
struct is_colocatable_err_details : std::bool_constant<
	std::is_default_constructible_v<T> &&
	std::is_copy_constructible_v<T>
> {};

template<typename T>
inline constexpr bool is_colocatable_err_details_v =
		is_colocatable_err_details<T>::value;

/// Concept for ErrDetails types that can be embedded in ColoError.
template<typename T>
concept ColocatableErrDetails_c =
		ErrDetails_c<T> && is_colocatable_err_details_v<T>;

class Error {
protected:
	int code_;
	ErrDetails *details_;

public:
	constexpr Error() noexcept : code_{mul::kn::noErr}, details_{nullptr}
	{}

	/// @brief Construct an Error with a given error code and details.
	/// @param ec The error code.
	/// @param details Pointer to the error details object; takes ownership.
	Error(int ec, PTR_OWNER_XFR ErrDetails *details) noexcept
		: code_{ec}, details_{details}
	{}

	~Error() {
		if (details_) {
			details_->del_self();
		}
	}

	Error(const Error &e) : code_{e.code_},
			details_{e.details_ ? e.details_->clone() : nullptr}
	{}

	Error(Error &&e) noexcept : code_{e.code_}, details_{e.details_} {
		e.details_ = nullptr;
	}

	Error& operator = (const Error &e) {
		if (this != &e) {
			if (this->details_) {
				this->details_->del_self();
			}
			this->code_ = e.code_;
			this->details_ = e.details_ ? e.details_->clone() : nullptr;
		}
		return *this;
	}

	Error& operator = (Error &&e) noexcept {
		if (this != &e) {
			if (this->details_) {
				this->details_->del_self();
			}
			this->code_ = e.code_;
			this->details_ = e.details_;
			e.details_ = nullptr;
		}
		return *this;
	}

	inline int code() const noexcept {
		return code_;
	}

	inline int value() const noexcept {
		return code_;
	}

	inline PTR_LIFETIME_BOUND ErrDetails *details() const noexcept {
		return details_;
	}

	inline PTR_PERM const char *e_cat() const noexcept {
		if (details_) {
			return details_->e_cat();
		}
		return kcs::psNone;
	}

	/// Get the error message as a C-string, if available.
	/// Returns nullptr if details don't provide a cached C-string.
	/// Use message() for a std::string that is always valid.
	inline PTR_LIFETIME_BOUND const char *e_mssg_or_null() const noexcept {
		if (details_) {
			return details_->e_mssg_or_null(code_);
		}
		return nullptr;
	}

	/// Get the error message as a std::string.
	/// Always returns a valid string.
	inline std::string message() const {
		if (details_) {
			return details_->message(code_);
		}
		return kcs::psNone;
	}

	/// Output the error code and message to an ostream.
	/// Format: "message (category: code)".
	/// Satisfies HasOut2OsFn_c concept for automatic operator<< support.
	inline std::ostream& out2os(std::ostream &os) const {
		if (details_) {
			details_->stream_to(os, code_);
			os << " (" << e_cat() << ": " << code_ << ')';
		} else {
			os << kcs::psNone;
		}
		return os;
	}

	void assign(int ec, PTR_OWNER_XFR ErrDetails *details) noexcept {
		if (details_ == details) {
			code_ = ec;
			return;
		}
		code_ = ec;
		if (this->details_) {
			this->details_->del_self();
		}
		details_ = details;
	}

	inline void clr() noexcept {
		assign(mul::kn::noErr, nullptr);
	}

	/// Return true if there is error.
	[[nodiscard]] inline bool constexpr failed() const noexcept {
		return code_ != mul::kn::noErr;
	}

	/// Eval to true if there is error.
	[[nodiscard]] inline explicit constexpr operator bool() const noexcept {
		return failed();
	}

	/// Equality comparison. Two errors are equal if they have the same code
	/// and the same error category (or both have no details).
	/// Uses O(1) pointer comparison when category_id() is available,
	/// falls back to string comparison otherwise.
	inline friend bool operator==(const Error& lhs, const Error& rhs) noexcept {
		if (lhs.code_ != rhs.code_) {
			return false;
		}
		// If codes are equal, compare categories if both have details.
		if (lhs.details_ && rhs.details_) {
			// Try O(1) pointer comparison first.
			const ErrCategoryId* lhsId = lhs.details_->category_id();
			const ErrCategoryId* rhsId = rhs.details_->category_id();
			if (lhsId && rhsId) {
				return lhsId == rhsId;
			}
			// Fall back to string comparison.
			return std::string_view{lhs.details_->e_cat()} ==
			       std::string_view{rhs.details_->e_cat()};
		}
		// Both must be nullptr for equality when codes match.
		return lhs.details_ == rhs.details_;
	}

	/// Three-way comparison. Compares by code first, then by category.
	/// Uses O(1) pointer comparison when category_id() is available,
	/// falls back to string comparison otherwise.
	inline friend std::strong_ordering operator<=>(
			const Error& lhs, const Error& rhs) noexcept
	{
		if (auto cmp = lhs.code_ <=> rhs.code_; cmp != 0) {
			return cmp;
		}
		// Codes are equal, compare categories.
		if (lhs.details_ && rhs.details_) {
			// Try O(1) pointer comparison first.
			const ErrCategoryId* lhsId = lhs.details_->category_id();
			const ErrCategoryId* rhsId = rhs.details_->category_id();
			if (lhsId && rhsId) {
				// Pointer comparison provides a stable (but arbitrary) ordering.
				return std::compare_three_way{}(lhsId, rhsId);
			}
		}
		// Fall back to string comparison.
		const char* lhsCat = lhs.details_ ? lhs.details_->e_cat() : "";
		const char* rhsCat = rhs.details_ ? rhs.details_->e_cat() : "";
		return std::string_view{lhsCat} <=> std::string_view{rhsCat};
	}

	/// Hash function support for use in unordered containers.
	/// Uses pointer-based hash when category_id() is available.
	inline friend std::size_t hash_value(const Error& e) noexcept {
		std::size_t h = std::hash<int>{}(e.code_);
		if (e.details_) {
			const ErrCategoryId* catId = e.details_->category_id();
			if (catId) {
				// O(1) pointer hash.
				std::size_t catHash = std::hash<const void*>{}(catId);
				h ^= catHash + 0x9e3779b9 + (h << 6) + (h >> 2);
			} else {
				// Fall back to string hash.
				std::size_t catHash = std::hash<std::string_view>{}(
						e.details_->e_cat());
				h ^= catHash + 0x9e3779b9 + (h << 6) + (h >> 2);
			}
		}
		return h;
	}
};

}  // namespace mul

/// std::hash specialization for mul::Error.
template<>
struct std::hash<mul::Error> {
	std::size_t operator()(const mul::Error& e) const noexcept {
		return hash_value(e);
	}
};

namespace mul {

/// Error with co-located details.
/// @note Only ErrDetails types that satisfy ColocatableErrDetails_c can be used.
///   Types like EnumErrDetails (static singletons) are not colocatable.
template<ColocatableErrDetails_c Details_t>
class ColoError {
	int code_;
	Details_t coloDetails_;
public:
	ColoError() noexcept : code_{mul::kn::noErr}
	{}

	template <class ... Types>
	ColoError(int code, Types&& ... args)
		: code_{code}, coloDetails_{std::forward<Types>(args)...}
	{}

	~ColoError() = default;

	ColoError(const ColoError<Details_t> &e)
		: code_{e.code_}, coloDetails_{e.coloDetails_}
	{}

	ColoError(ColoError<Details_t> &&e)
		: code_{e.code_}, coloDetails_{std::move(e.coloDetails_)}
	{}

	ColoError& operator = (const ColoError<Details_t> &e) {
		if (this != &e) {
			code_ = e.code();
			coloDetails_ = e.coloDetails_;
		}
		return *this;
	}

	ColoError& operator = (ColoError<Details_t> &&e) {
		if (this != &e) {
			code_ = e.code();
			coloDetails_ = std::move(e.coloDetails_);
		}
		return *this;
	}

	inline int code() const noexcept {
		return code_;
	}

	inline int value() const noexcept {
		return code_;
	}

	inline PTR_PERM const char *e_cat() const noexcept {
		return coloDetails_.e_cat();
	}

	/// Get the error message as a C-string, if available.
	/// Returns nullptr if details don't provide a cached C-string.
	/// Use message() for a std::string that is always valid.
	inline PTR_LIFETIME_BOUND const char *e_mssg_or_null() const noexcept {
		return coloDetails_.e_mssg_or_null(code_);
	}

	/// Get the error message as a std::string.
	/// Always returns a valid string.
	inline std::string message() const {
		return coloDetails_.message(code_);
	}

	/// Output the error code and message to an ostream.
	/// Format: "message (category: code)".
	/// Satisfies HasOut2OsFn_c concept for automatic operator<< support.
	inline std::ostream& out2os(std::ostream &os) const {
		if (code_ != mul::kn::noErr) {
			coloDetails_.stream_to(os, code_);
			os << " (" << e_cat() << ": ";
			os << code_ << ')';
		} else {
			os << kcs::psNone;
		}
		return os;
	}

	inline const Details_t &details() const noexcept {
		return coloDetails_;
	}

	inline Details_t &details() noexcept {
		return coloDetails_;
	}

	inline void assign(int ec, const Details_t &details) {
		code_ = ec;
		coloDetails_ = details;
	}

	inline void assign(int ec, Details_t &&details) noexcept {
		code_ = ec;
		coloDetails_ = std::move(details);
	}

	inline void clr() noexcept {
		code_ = mul::kn::noErr;
		coloDetails_ = {};
	}

	/// Copy this error into a non-colo Error.
	void copy_to(Error *err) {
		err->assign(this->code_, coloDetails_.clone());
	}

	/// Return true if there is error.
	[[nodiscard]] inline bool constexpr failed() const noexcept {
		return code_ != mul::kn::noErr;
	}

	/// Eval to true if there is error.
	[[nodiscard]] inline explicit constexpr operator bool() const noexcept {
		return failed();
	}

	/// Equality comparison. Two errors are equal if they have the same code
	/// and the same error category.
	/// Uses O(1) pointer comparison when category_id() is available.
	inline friend bool operator==(const ColoError& lhs, const ColoError& rhs)
			noexcept
	{
		if (lhs.code_ != rhs.code_) {
			return false;
		}
		// Try O(1) pointer comparison first.
		const ErrCategoryId* lhsId = lhs.coloDetails_.category_id();
		const ErrCategoryId* rhsId = rhs.coloDetails_.category_id();
		if (lhsId && rhsId) {
			return lhsId == rhsId;
		}
		// Fall back to string comparison.
		return std::string_view{lhs.coloDetails_.e_cat()} ==
		       std::string_view{rhs.coloDetails_.e_cat()};
	}

	/// Three-way comparison. Compares by code first, then by category.
	/// Uses O(1) pointer comparison when category_id() is available.
	inline friend std::strong_ordering operator<=>(
			const ColoError& lhs, const ColoError& rhs) noexcept
	{
		if (auto cmp = lhs.code_ <=> rhs.code_; cmp != 0) {
			return cmp;
		}
		// Try O(1) pointer comparison first.
		const ErrCategoryId* lhsId = lhs.coloDetails_.category_id();
		const ErrCategoryId* rhsId = rhs.coloDetails_.category_id();
		if (lhsId && rhsId) {
			return std::compare_three_way{}(lhsId, rhsId);
		}
		// Fall back to string comparison.
		return std::string_view{lhs.coloDetails_.e_cat()} <=>
		       std::string_view{rhs.coloDetails_.e_cat()};
	}

	/// Hash function support for use in unordered containers.
	/// Uses pointer-based hash when category_id() is available.
	inline friend std::size_t hash_value(const ColoError& e) noexcept {
		std::size_t h = std::hash<int>{}(e.code_);
		const ErrCategoryId* catId = e.coloDetails_.category_id();
		if (catId) {
			std::size_t catHash = std::hash<const void*>{}(catId);
			h ^= catHash + 0x9e3779b9 + (h << 6) + (h >> 2);
		} else {
			std::size_t catHash =
					std::hash<std::string_view>{}(e.coloDetails_.e_cat());
			h ^= catHash + 0x9e3779b9 + (h << 6) + (h >> 2);
		}
		return h;
	}
};

}  // namespace mul

/// std::hash specialization for mul::ColoError.
template<mul::ColocatableErrDetails_c Details_t>
struct std::hash<mul::ColoError<Details_t>> {
	std::size_t operator()(const mul::ColoError<Details_t>& e) const noexcept {
		return hash_value(e);
	}
};

namespace mul {

/// Derived class of Error.
template<class T>
concept Error_c = std::is_base_of_v<Error, T>;


// ============================================================================
// Category Comparison Helpers
// ============================================================================

/// Check if two errors have the same category.
/// Uses O(1) pointer comparison when category_id() is available.
inline bool is_same_category(const Error& lhs, const Error& rhs) noexcept {
	if (!lhs.details() || !rhs.details()) {
		return lhs.details() == rhs.details();
	}
	const ErrCategoryId* lhsId = lhs.details()->category_id();
	const ErrCategoryId* rhsId = rhs.details()->category_id();
	if (lhsId && rhsId) {
		return lhsId == rhsId;
	}
	return std::string_view{lhs.e_cat()} == std::string_view{rhs.e_cat()};
}

/// Check if an Error and a ColoError have the same category.
/// Uses O(1) pointer comparison when category_id() is available.
template<ColocatableErrDetails_c D>
bool is_same_category(const Error& e, const ColoError<D>& ce) noexcept {
	if (!e.details()) {
		return false;  // Error has no category.
	}
	const ErrCategoryId* eId = e.details()->category_id();
	const ErrCategoryId* ceId = ce.details().category_id();
	if (eId && ceId) {
		return eId == ceId;
	}
	return std::string_view{e.e_cat()} == std::string_view{ce.e_cat()};
}

/// Check if a ColoError and an Error have the same category (reverse order).
template<ColocatableErrDetails_c D>
bool is_same_category(const ColoError<D>& ce, const Error& e) noexcept {
	return is_same_category(e, ce);
}

/// Check if two ColoErrors have the same category.
template<ColocatableErrDetails_c D1, ColocatableErrDetails_c D2>
bool is_same_category(const ColoError<D1>& lhs, const ColoError<D2>& rhs)
		noexcept
{
	const ErrCategoryId* lhsId = lhs.details().category_id();
	const ErrCategoryId* rhsId = rhs.details().category_id();
	if (lhsId && rhsId) {
		return lhsId == rhsId;
	}
	return std::string_view{lhs.e_cat()} == std::string_view{rhs.e_cat()};
}

// ============================================================================
// Singleton Category Pattern
// ============================================================================

/// Error category singleton. Each unique StrLiteral creates a unique category
/// type with a single static instance. Category comparison is O(1) pointer
/// comparison instead of string comparison.
/// @tparam sErrCat  Compile-time string literal for category name.
template<StrLiteral sErrCat>
class ErrCategory : public ErrCategoryId {
	ErrCategory() = default;
public:
	ErrCategory(const ErrCategory&) = delete;
	ErrCategory& operator=(const ErrCategory&) = delete;

	/// Get the singleton instance for this category.
	static const ErrCategory& instance() noexcept {
		static const ErrCategory inst;
		return inst;
	}

	/// Get the category name.
	constexpr const char* name() const noexcept {
		return sErrCat.c_str();
	}

	/// Compare categories by pointer identity.
	friend bool operator==(
		const ErrCategory& lhs, const ErrCategory& rhs) noexcept
	{
		return &lhs == &rhs;
	}
};

/// Helper to get category singleton for an error enum.
/// Default implementation returns nullptr (falls back to string comparison).
/// Specialize this to provide O(1) category comparison for your enum.
/// @code
///   inline constexpr StrLiteral kMyErrCat{"MyApp"};
///   template<>
///   struct ErrEnumCategory<MyErr> {
///   	static const ErrCategoryId* get() noexcept {
///   		return &ErrCategory<kMyErrCat>::instance();
///   	}
///   };
/// @endcode
template<typename E>
struct ErrEnumCategory {
	static const ErrCategoryId* get() noexcept { return nullptr; }
};


// ============================================================================
// Enum-based Error Codes
// ============================================================================

/// Trait to check if an enum is an error code enum.
/// Specialize this for your enum to enable make_error().
/// @code
///   	enum class MyErr { Ok = 0, NotFound = 1, Timeout = 2 };
///   	template<> struct is_error_enum<MyErr> : std::true_type {};
/// @endcode
template<typename E>
struct is_error_enum : std::false_type {};

template<typename E>
inline constexpr bool is_error_enum_v = is_error_enum<E>::value;

/// Concept for error enums.
template<typename E>
concept ErrorEnum_c = std::is_enum_v<E> && is_error_enum_v<E>;

/// Trait to map error enum values to message strings.
/// Specialize this for your enum to provide code→message mapping.
/// @code
///   template<>
///   struct ErrEnumMssg<MyErr> {
///   	static constexpr const char* message(MyErr e) noexcept {
///   		switch (e) {
///   			case MyErr::Ok:       return "Success";
///   			case MyErr::NotFound: return "Not found";
///   			case MyErr::Timeout:  return "Timeout";
///   			default:              return "Unknown error";
///   		}
///   	}
///   	static constexpr const char* category() noexcept {
///   		return "MyApp";
///   	}
///   };
/// @endcode
template<typename E>
struct ErrEnumMssg;

/// ErrDetails implementation for enum-based errors.
/// Message is looked up from ErrEnumMssg<E> at runtime using the code passed to e_mssg().
/// Does NOT store the enum value - the code is stored in Error, not in details.
/// @tparam E  Error enum type (must have is_error_enum<E> specialized).
template<ErrorEnum_c E>
class EnumErrDetails : public ErrDetails {
public:
	constexpr EnumErrDetails() noexcept = default;

	PTR_PERM const char* e_cat() const noexcept override {
		return ErrEnumMssg<E>::category();
	}

	/// Return category id for O(1) comparison if ErrEnumCategory<E> is
	/// specialized.
	PTR_PERM const ErrCategoryId* category_id() const noexcept override {
		return ErrEnumCategory<E>::get();
	}

	/// Output message from code. The code is cast back to enum E for lookup.
	std::ostream& stream_to(std::ostream &os, int ec) const override {
		os << ErrEnumMssg<E>::message(static_cast<E>(ec));
		return os;
	}

	/// Return message as std::string from code.
	std::string message(int ec) const override {
		return std::string{ErrEnumMssg<E>::message(static_cast<E>(ec))};
	}

	/// Look up message from code. The code is cast back to enum E for lookup.
	/// Returns the static C-string from ErrEnumMssg<E>.
	PTR_LIFETIME_BOUND const char* e_mssg_or_null(int ec) const noexcept
			override
	{
		return ErrEnumMssg<E>::message(static_cast<E>(ec));
	}

	void del_self() noexcept override {
		// EnumErrDetails is typically a static singleton per enum type.
		// No deallocation needed.
	}

	/// Clone returns self - this is a static singleton.
	PTR_PERM ErrDetails* clone() noexcept override {
		return const_cast<EnumErrDetails*>(this);
	}

	void* operator new(size_t) = delete;

private:
	void operator delete(void*) {}
};

/// EnumErrDetails is NOT colocatable - it's a static singleton per enum type.
/// Using it in ColoError would defeat its purpose (one instance per type).
template<ErrorEnum_c E>
struct is_colocatable_err_details<EnumErrDetails<E>> : std::false_type {};

/// Get the singleton ErrDetails instance for an error enum type.
/// One instance per enum TYPE (not per value), since the code is passed
/// to e_mssg().
template<ErrorEnum_c E>
inline EnumErrDetails<E>* get_enum_err_details() noexcept {
	static EnumErrDetails<E> instance;
	return &instance;
}

/// Trait to get static EnumErrDetails instance for an enum type.
/// Default implementation uses get_enum_err_details<E>().
/// Can be specialized for custom behavior.
template<typename E>
struct ErrEnumDetails {
	static EnumErrDetails<E>* get() noexcept {
		return get_enum_err_details<E>();
	}
};

/// Create a "categorical" Error from an error enum value.
/// Requires is_error_enum<E> and ErrEnumMssg<E> to be specialized.
/// Uses a static singleton per enum TYPE for safe lifetime management.
/// @note The returned Error holds a pointer to a static EnumErrDetails
///   instance that is shared by all values of the same enum type.
///   The error code is stored in Error::code_, not in the details
///   (though an implementation could choose to store it in both).
/// @note For code value 0 (e.g., `E::Ok`), this returns `Error{0, details}`
///   with non-null details/category, which is semantically different from a
///   default-constructed `Error{}` (`details()==nullptr`, category `"none"`).
///   Both report `failed()==false`, but they are not equal.
template<ErrorEnum_c E>
Error mk_cat_error(E e) noexcept {
	// Get static instance for this enum type.
	EnumErrDetails<E>* details = ErrEnumDetails<E>::get();
	return Error{static_cast<int>(e), details};
}


// ============================================================================
// Category Equivalence
// ============================================================================

/// Trait to define equivalence between error enums from different categories.
/// Specialize this to define cross-category error equivalence.
/// @code
///   // MyErr::NotFound is equivalent to std::errc::no_such_file_or_directory
///   template<>
///   struct ErrEquivalent<MyErr, std::errc> {
///   	static bool equivalent(MyErr lhs, std::errc rhs) noexcept {
///   		if (lhs == MyErr::NotFound &&
///   			rhs == std::errc::no_such_file_or_directory)
///   			return true;
///   		return false;
///   	}
///   };
/// @endcode
template<typename E1, typename E2>
struct ErrEquivalent {
	/// Default: no equivalence between different enum types.
	static constexpr bool equivalent(E1, E2) noexcept { return false; }
};

/// Same-type equivalence is just equality.
template<typename E>
struct ErrEquivalent<E, E> {
	static constexpr bool equivalent(E lhs, E rhs) noexcept {
		return lhs == rhs;
	}
};

/// Check if two error enum values are equivalent.
/// Works across different enum types if ErrEquivalent is specialized.
template<typename E1, typename E2>
	requires (std::is_enum_v<E1> && std::is_enum_v<E2>)
bool is_equivalent(E1 e1, E2 e2) noexcept {
	return ErrEquivalent<E1, E2>::equivalent(e1, e2);
}

/// Check if an Error is equivalent to an error enum value.
/// Uses O(1) pointer comparison when ErrEnumCategory<E> is specialized.
template<ErrorEnum_c E>
bool is_equivalent(const Error& err, E e) noexcept {
	if (err.code() != static_cast<int>(e)) {
		return false;
	}
	// Try O(1) category comparison first.
	const ErrCategoryId* enumCatId = ErrEnumCategory<E>::get();
	if (enumCatId && err.details()) {
		const ErrCategoryId* errCatId = err.details()->category_id();
		if (errCatId) {
			return enumCatId == errCatId;
		}
	}
	// Fall back to string comparison.
	return std::string_view{err.e_cat()} == ErrEnumMssg<E>::category();
}

/// A type of ErrDetails with a static C-string message that can't be
/// dynamically allocated. All instances must be global or (globally) static
/// that will be available "permanently"; new and delete operations are
/// disabled.
/// @tparam sErrCat  Compile-time string literal for error category name.
///
/// @code
///   // WRONG: stack allocation - will cause dangling pointer!
///   // StaticCstrErrMssg<"mycat"> localErr{"bad"};  // DON'T DO THIS
///
///   // Usage example
///   Error foo() {
///   	static const StaticCstrErrMssg<"mycat"> kMyErr1{"err-1"};
///   	static const StaticCstrErrMssg<"mycat"> kMyErr2{"err-2"};
///   	if (some_condition) {
///   		return Error{1, &kMyErr1};  // OK - kMyErr1 is static
///   	}
///   	if (some_other_condition) {
///   		return Error{1, &kMyErr2};  // OK - kMyErr2 is static
///   	}
///   	return Error{};  // no error
///  }
/// @endcode
///
/// @warning This class MUST only be instantiated as a global variable or
///  static local. Stack allocation will cause undefined behavior because
///  clone() returns `this` pointer, which will dangle after the stack
///  frame is destroyed. There is no compile-time enforcement of this
///  constraint; violating it is a programmer error.
/// @see StaticStrErrMssg for a similar type with std::string message instead
///  of static C-string. Use this when you have a fixed message known at
///  compile time.
template<StrLiteral sErrCat>
struct StaticCstrErrMssg : public ErrDetails {
	constexpr explicit StaticCstrErrMssg(
			PTR_PERM const char* mssg = kcs::psNone) noexcept
		: mssg_{mssg}
	{}

	PTR_PERM const char* e_cat() const noexcept final {
		return sErrCat.c_str();
	}

	PTR_PERM const ErrCategoryId* category_id() const noexcept final {
		return &ErrCategory<sErrCat>::instance();
	}

	std::string message(int) const final {
		return mssg_ ? mssg_ : kcs::psNone;
	}

	PTR_LIFETIME_BOUND const char* e_mssg_or_null(int) const noexcept final {
		return mssg_;
	}

	std::ostream& stream_to(std::ostream &os, int) const final {
		os << (mssg_ ? mssg_ : kcs::psNone);
		return os;
	}

	void del_self() noexcept final
	{}

	PTR_PERM ErrDetails* clone() noexcept final {
		return this;
	}

	void* operator new(size_t) = delete;

	constexpr PTR_PERM const char* c_str() const noexcept {
		return mssg_;
	}

private:
	PTR_PERM const char* const mssg_;

	// Since base class has destructors,
	// can't do "void operator delete(void*) = delete".
	// So we make it private to achieve the same effect.
	void operator delete(void*) {}
};

/// Base class for string-based error message implementation of ErrDetails.
/// @tparam sErrCat  Compile-time string literal for error category name.
template<StrLiteral sErrCat>
class StrErrMssgBase : public ErrDetails {
protected:
	std::string mssg_;

public:
	StrErrMssgBase(const std::string &mssg="") : mssg_{mssg}
	{}

	StrErrMssgBase(std::string &&mssg) noexcept : mssg_{std::move(mssg)}
	{}

	PTR_PERM const char *e_cat() const noexcept final {
		return sErrCat.c_str();
	}

	/// Return pointer to category singleton for O(1) comparison.
	PTR_PERM const ErrCategoryId *category_id() const noexcept final {
		return &ErrCategory<sErrCat>::instance();
	}

	/// Return the stored message as std::string.
	std::string message(int) const override {
		return mssg_;
	}

	/// Return the stored message as C-string.
	PTR_LIFETIME_BOUND const char *e_mssg_or_null(int) const noexcept final {
		return mssg_.c_str();
	}

	std::ostream& stream_to(std::ostream &os, int ec) const final {
		os << mssg_;
		return os;
	}

protected:
	~StrErrMssgBase() = default;
};

/// StaticCstrErrMssg is NOT colocatable - it must only be used as global/static.
/// Embedding it in ColoError would violate its design constraint.
template<StrLiteral sErrCat>
struct is_colocatable_err_details<StaticCstrErrMssg<sErrCat>>
		: std::false_type
{};

/// A type of ErrDetails with a specific error message that can't be dynamically
/// allocated. All instances must be global or (globally) static that will
/// be available "permanently"; new and delete operations are disabled.
///
/// @warning This class MUST only be instantiated as a global variable or
///  static local. Stack allocation will cause undefined behavior because
///  clone() returns `this` pointer, which will dangle after the stack
///  frame is destroyed. There is no compile-time enforcement of this
///  constraint; violating it is a programmer error.
///
/// @tparam sErrCat  Compile-time string literal for error category name.
///
/// @code
///   // WRONG: stack allocation - will cause dangling pointer!
///   // StaticStrErrMssg<"mycat"> localErr{"bad"};  // DON'T DO THIS
///
///   // Usage example
///   Error foo() {
///   	static const StaticStrErrMssg<"mycat"> kMyErr1{"err-1"};
///   	static const StaticStrErrMssg<"mycat"> kMyErr2{"err-2"};
///   	if (some_condition) {
///   		return Error{1, &kMyErr1};  // OK - kMyErr1 is static
///   	}
///   	if (some_other_condition) {
///   		return Error{1, &kMyErr2};  // OK - kMyErr2 is static
///   	}
///   	return Error{};  // no error
///  }
/// @endcode
///
/// @see StaticCstrErrMssg for a similar type with static C-string message
///  instead of std::string. Use this when you need a specific message that is
///  not known at compile time.
template<StrLiteral sErrCat>
struct StaticStrErrMssg : public StrErrMssgBase<sErrCat> {

	using StrErrMssg_t = StaticStrErrMssg<sErrCat>;

	using StrErrMssgBase<sErrCat>::StrErrMssgBase;

	void* operator new(size_t) = delete;

	void del_self() noexcept final
	{}

	PTR_PERM ErrDetails *clone() noexcept final {
		return this;
	}

private:
	// Since base class has destructors,
	// can't do "void operator delete(void*) = delete".
	// So we make it private to achieve the same effect.
	void operator delete(void*) {};
};

/// StaticStrErrMssg is NOT colocatable - it must only be used as global/static.
/// Embedding it in ColoError would violate its design constraint.
template<StrLiteral sErrCat>
struct is_colocatable_err_details<StaticStrErrMssg<sErrCat>> : std::false_type
{};

/// String-based error message implementation of ErrDetails.
/// @tparam sErrCat  Compile-time string literal for error category name.
/// @tparam heapAlloc  If true, instances are heap-allocated and del_self()
///   will invoke allocator deallocation. If false, instances are stack/embedded
///   and del_self() is a no-op. Default: false -- StrErrMssg is on stack or
///   static global. A non-heap instance can be created with normal
///   constructors; a heap instance can be created with the static mk()
///   methods. A non-heap instance will be automatically cloned (clone()
///   method) to a heap instance.
/// @tparam Allocator  Allocator template for heap allocation
///   (default: std::allocator).
///
/// @code
///   // Stack or embedded use is fine for heapAlloc=false
///   ColoStrErrMssg<"mycat"> local{"error message"};
///
///   // Heap allocation is intentionally disabled for heapAlloc=false
///   // auto* bad = new ColoStrErrMssg<"mycat">{"error message"};
///   // ^ compile error: operator new is deleted
///
///   // Use the heap-enabled form instead
///   auto* ok = DynaStrErrMssg<"mycat">::mk("error message");
/// @endcode
template<StrLiteral sErrCat, bool heapAlloc=false,
		template<typename> typename Allocator=std::allocator>
class StrErrMssg : public StrErrMssgBase<sErrCat>,
		private Allocator<StrErrMssg<sErrCat, true, Allocator>>
{
public:
	using HeapStrErrMssg_t = StrErrMssg<sErrCat, true, Allocator>;
	using Alloc_t = Allocator<HeapStrErrMssg_t>;
	using AllocTraits_t = std::allocator_traits<Alloc_t>;
	static_assert(Allocator_c<Alloc_t>,
			"Allocator must satisfy Allocator_c for StrErrMssg heap type");

	virtual ~StrErrMssg() = default;
	StrErrMssg(const StrErrMssg&) = default;
	StrErrMssg(StrErrMssg&&) = default;
	StrErrMssg& operator=(const StrErrMssg&) = default;
	StrErrMssg& operator=(StrErrMssg&&) = default;

	inline void del_self() noexcept final {
		if constexpr (heapAlloc) {
			// Save allocator state before destroying *this; after destructor,
			// the allocator base subobject is no longer alive, so deallocate
			// must use an equivalent saved allocator instance.
			Alloc_t alloc{static_cast<Alloc_t&>(*this)};
			AllocTraits_t::destroy(alloc,
					static_cast<HeapStrErrMssg_t*>(this));
			AllocTraits_t::deallocate(alloc,
					static_cast<HeapStrErrMssg_t*>(this), 1);
		}
	}

	[[nodiscard]] inline PTR_OWNER_XFR HeapStrErrMssg_t *clone() final
	{
		return mk_heap_from(*this);
	}

	StrErrMssg(const std::string &mssg="") requires(!heapAlloc)
		: StrErrMssgBase<sErrCat>{mssg}, Alloc_t{}
	{}

	StrErrMssg(std::string &&mssg) noexcept requires(!heapAlloc)
		: StrErrMssgBase<sErrCat>{std::move(mssg)}, Alloc_t{}
	{}

	template<typename... AllocArgs>
	StrErrMssg(std::allocator_arg_t,
			const std::string& mssg,
			AllocArgs&&... allocArgs) requires(!heapAlloc)
		: StrErrMssgBase<sErrCat>{mssg},
		  Alloc_t{std::forward<AllocArgs>(allocArgs)...}
	{}

	template<typename... AllocArgs>
	StrErrMssg(std::allocator_arg_t,
			std::string&& mssg,
			AllocArgs&&... allocArgs) noexcept requires(!heapAlloc)
		: StrErrMssgBase<sErrCat>{std::move(mssg)},
		  Alloc_t{std::forward<AllocArgs>(allocArgs)...}
	{}

	static HeapStrErrMssg_t *mk(const std::string &mssg) requires(heapAlloc)
	{
		return mk_heap_with_alloc(Alloc_t{}, mssg);
	}

	static HeapStrErrMssg_t *mk(std::string &&mssg) requires(heapAlloc)
	{
		return mk_heap_with_alloc(Alloc_t{}, std::move(mssg));
	}

	template<typename... AllocArgs>
	static HeapStrErrMssg_t* mk(std::allocator_arg_t,
			const std::string& mssg,
			AllocArgs&&... allocArgs) requires(heapAlloc)
	{
		return mk_heap_with_alloc(
				Alloc_t{std::forward<AllocArgs>(allocArgs)...},
				mssg);
	}

	template<typename... AllocArgs>
	static HeapStrErrMssg_t* mk(std::allocator_arg_t,
			std::string&& mssg,
			AllocArgs&&... allocArgs) requires(heapAlloc)
	{
		return mk_heap_with_alloc(
				Alloc_t{std::forward<AllocArgs>(allocArgs)...},
				std::move(mssg));
	}

	void* operator new(size_t) requires(!heapAlloc) = delete;

private:
	template<bool SrcHeapAlloc>
	static HeapStrErrMssg_t* mk_heap_from(
			const StrErrMssg<sErrCat, SrcHeapAlloc, Allocator>& src)
	{
		return mk_heap_with_alloc(
				Alloc_t{static_cast<const Alloc_t&>(src)}, src);
	}

	template<typename Msg_t>
	static HeapStrErrMssg_t* mk_heap_with_alloc(Alloc_t alloc, Msg_t&& mssg)
	{
		auto* p = AllocTraits_t::allocate(alloc, 1);
		try {
			new(p) HeapStrErrMssg_t(std::allocator_arg, alloc,
					std::forward<Msg_t>(mssg));
		} catch (...) {
			AllocTraits_t::deallocate(alloc, p, 1);
			throw;
		}
		return p;
	}

	inline void *operator new(size_t, void *ptr) {
		return ptr;
	}

	StrErrMssg(const std::string &mssg="") requires(heapAlloc)
		: StrErrMssgBase<sErrCat>{mssg}, Alloc_t{}
	{}

	StrErrMssg(std::string &&mssg) noexcept requires(heapAlloc)
		: StrErrMssgBase<sErrCat>{std::move(mssg)}, Alloc_t{}
	{}

	StrErrMssg(std::allocator_arg_t,
			const Alloc_t& alloc,
			const std::string& mssg) requires(heapAlloc)
		: StrErrMssgBase<sErrCat>{mssg}, Alloc_t{alloc}
	{}

	StrErrMssg(std::allocator_arg_t,
			const Alloc_t& alloc,
			std::string&& mssg) noexcept requires(heapAlloc)
		: StrErrMssgBase<sErrCat>{std::move(mssg)}, Alloc_t{alloc}
	{}

	template<bool SrcHeapAlloc>
	StrErrMssg(std::allocator_arg_t,
			const Alloc_t& alloc,
			const StrErrMssg<sErrCat, SrcHeapAlloc, Allocator>& src)
			requires(heapAlloc)
		: StrErrMssgBase<sErrCat>{
				static_cast<const StrErrMssgBase<sErrCat>&>(src).message(0)},
		  Alloc_t{alloc}
	{}

	friend class StrErrMssg<sErrCat, true, Allocator>;

	friend class StrErrMssg<sErrCat, false, Allocator>;
};

template<StrLiteral sErrCat,
		template<typename> typename Allocator=std::allocator>
using DynaStrErrMssg = StrErrMssg<sErrCat, true, Allocator>;

template<StrLiteral sErrCat,
		template<typename> typename Allocator=std::allocator>
using ColoStrErrMssg = StrErrMssg<sErrCat, false, Allocator>;

}  // namespace mul


// ============================================================================
// Error Category Definition Macros
// ============================================================================
// These macros simplify the boilerplate required to define a new error
// category with enum-based error codes.
//
// IMPORTANT: MUL_DEF_ERR_MSGS must be used at GLOBAL SCOPE (outside any
// namespace), similar to std::hash specializations. MUL_DEF_ERR_ENUM can
// be used inside a namespace if desired.
//
// Usage:
//   // In header file:
//   namespace myns {
//   MUL_DEF_ERR_ENUM(PbMergeErr, kNone, kParseFailed, kTypeMismatch, kMergeFailed)
//   }  // namespace myns
//   // At global scope:
//   MUL_DEF_ERR_MSGS(myns::PbMergeErr, "pb_merge",
//       "Success", "Failed to parse", "Type mismatch", "Merge failed")
//
// This generates:
//   - enum class PbMergeErr : int { kNone = 0, kParseFailed = 1, ... }
//   - mul::is_error_enum<PbMergeErr> specialization
//   - mul::ErrEnumMssg<PbMergeErr> with category() and message()
//   - mul::ErrEnumCategory<PbMergeErr> for O(1) comparison
//   - Compile-time StrLiteral constant kPbMergeErrCat for the category name
// ============================================================================

/// Define an error enum class with sequential int values starting from 0.
/// Can be used inside a namespace.
/// @param EnType  The enum class type name.
/// @param ...     The enumerator names (e.g., kNone, kError1, kError2).
#define MUL_DEF_ERR_ENUM(EnType, ...)  \
	enum class EnType : int { __VA_ARGS__ };

/// Define error category traits for an error enum.
/// This macro generates:
/// - A StrLiteral constant for the category name (k<EnType>Cat)
/// - is_error_enum<EnType> specialization
/// - ErrEnumMssg<EnType> with category() and message()
/// - ErrEnumCategory<EnType> for O(1) comparison
///
/// No practical limit on number of error values (constexpr array-based).
///
/// @param EnType   The enum class type (must be already defined,
///   without namespace).
/// @param catName  String literal for the category name (e.g., "pb_merge").
/// @param ...      Message strings for each enum value, in order.
///
/// Example:
/// @code
///   MUL_DEF_ERR_ENUM(MyErr, kNone, kNotFound, kTimeout)
///   MUL_DEF_ERR_MSGS(MyErr, "myapp", "Success", "Not found", "Timeout")
/// @endcode
///
/// @note MUST be used at global scope (outside any namespace).
/// @note For enums defined inside a namespace, use MUL_DEF_ERR_MSGS_NS instead.
#define MUL_DEF_ERR_MSGS(EnType, catName, ...)  \
	inline constexpr ::mul::StrLiteral k##EnType##Cat{catName};  \
	namespace mul {  \
	template<> struct is_error_enum<EnType> : ::std::true_type {};  \
	template<> struct ErrEnumMssg<EnType> {  \
		static constexpr const char* kMsgs_[] = { __VA_ARGS__ };  \
		static constexpr const char* message(EnType _e) noexcept {  \
			auto idx = static_cast<unsigned>(_e);  \
			if (idx < sizeof(kMsgs_) / sizeof(kMsgs_[0])) {  \
				return kMsgs_[idx];  \
			}  \
			return ::mul::kcs::psUnknownErr;  \
		}  \
		static constexpr const char* category() noexcept {  \
			return ::k##EnType##Cat.c_str();  \
		}  \
	};  \
	template<> struct ErrEnumCategory<EnType> {  \
		static const ErrCategoryId* get() noexcept {  \
			return &ErrCategory<::k##EnType##Cat>::instance();  \
		}  \
	};  \
	}  /* namespace mul */

/// Define error category traits for an enum defined inside a namespace.
/// Similar to MUL_DEF_ERR_MSGS but takes the namespace separately.
///
/// No practical limit on number of error values (constexpr array-based).
///
/// @param NsName   The namespace containing the enum (e.g., myns).
/// @param EnType   The enum class type name (without namespace qualifier).
/// @param catName  String literal for the category name.
/// @param ...      Message strings for each enum value, in order.
///
/// Example:
/// @code
///   namespace myns {
///   MUL_DEF_ERR_ENUM(MyErr, kNone, kNotFound, kTimeout)
///   }
///   MUL_DEF_ERR_MSGS_NS(myns, MyErr, "myapp", "Success",
///   		"Not found", "Timeout")
/// @endcode
///
/// @note MUST be used at global scope (outside any namespace).
#define MUL_DEF_ERR_MSGS_NS(NsName, EnType, catName, ...)  \
	inline constexpr ::mul::StrLiteral k##EnType##Cat{catName};  \
	namespace mul {  \
	template<> struct is_error_enum<NsName::EnType> : ::std::true_type {};  \
	template<> struct ErrEnumMssg<NsName::EnType> {  \
		static constexpr const char* kMsgs_[] = { __VA_ARGS__ };  \
		static constexpr const char* message(NsName::EnType _e) noexcept {  \
			auto idx = static_cast<unsigned>(_e);  \
			if (idx < sizeof(kMsgs_) / sizeof(kMsgs_[0])) {  \
				return kMsgs_[idx];  \
			}  \
			return ::mul::kcs::psUnknownErr;  \
		}  \
		static constexpr const char* category() noexcept {  \
			return ::k##EnType##Cat.c_str();  \
		}  \
	};  \
	template<> struct ErrEnumCategory<NsName::EnType> {  \
		static const ErrCategoryId* get() noexcept {  \
			return &ErrCategory<::k##EnType##Cat>::instance();  \
		}  \
	};  \
	}  // namespace mul

/// Combined macro to define both the error enum and its category traits.
/// @param EnType   The enum class type name to create.
/// @param catName  String literal for the category name.
/// @param enumList A parenthesized list of enumerator names.
/// @param msgList  A parenthesized list of message strings.
///
/// Example:
/// @code
///   MUL_DEF_ERR_CAT(PbMergeErr, "pb_merge",
///   		(kNone, kParseFailed, kTypeMismatch, kMergeFailed),
///   		("Success", "Parse failed", "Type mismatch", "Merge failed"))
/// @endcode
#define _MUL_UNWRAP(...) __VA_ARGS__
#define MUL_DEF_ERR_CAT(EnType, catName, enumList, msgList)  \
	MUL_DEF_ERR_ENUM(EnType, _MUL_UNWRAP enumList)  \
	MUL_DEF_ERR_MSGS(EnType, catName, _MUL_UNWRAP msgList)


#endif  // MUL_BASE_ERROR_HPP_
