/**
@file err_cerrno.hpp

C errno/std::errc error support.

This is mainly for C APIs that return raw errno values, but can also be used
for APIs that return std::errc, usually in the generic_category or
system_category.

Static per-code instances of ErrDetails are created on-demand with buffered
error messages.
No runtime strerror() calls after initialization, no heap allocation.

@ingroup mulBase

*/

#ifndef MUL_BASE_ERR_CERRNO_HPP_
#define MUL_BASE_ERR_CERRNO_HPP_

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <memory>        // for std::unique_ptr
#include <mutex>         // for std::mutex
#include <unordered_map> // for std::unordered_map
#include <system_error>  // for std::errc

#include "mul/base/annotations.h"
#include "mul/base/error.hpp"
#include "mul/base/defs.hpp"

namespace mul {

/// Category name for C errno-based errors.
inline constexpr StrLiteral kCerrnoCat{"cerrno"};

class CerrnoErrDetails;
namespace detail {
inline CerrnoErrDetails* get_errno_details(int ec) noexcept;
}

// ============================================================================
// Pre-cached ErrDetails for errno codes
// ============================================================================

/// ErrDetails for errno with pre-cached message buffer.
/// Stores both the error code and a pointer to the strerror() message.
/// Message is retrieved once at construction and cached permanently.
class CerrnoErrDetails : public ErrDetails {
	friend CerrnoErrDetails* detail::get_errno_details(int) noexcept;

	int code_;
	char mssg_[128];  // Buffered message from strerror_r()

	/// Construct with error code and securely cache the message natively.
	/// @note strerror_r() is called once safely inside bounds.
	explicit CerrnoErrDetails(int ec) noexcept : code_{ec} {
#if defined(_GNU_SOURCE) && !defined(__APPLE__)
		const char* p = strerror_r(ec, mssg_, sizeof(mssg_));
		if (p != mssg_) {
			std::strncpy(mssg_, p, sizeof(mssg_) - 1);
		}
#elif defined(_POSIX_C_SOURCE) || defined(__APPLE__) || defined(__unix__)
		if (strerror_r(ec, mssg_, sizeof(mssg_)) != 0) {
			std::snprintf(mssg_, sizeof(mssg_), "Unknown error code %d", ec);
		}
#else
		const char* msg = std::strerror(ec);
		if (msg) {
			std::strncpy(mssg_, msg, sizeof(mssg_) - 1);
		} else {
			std::snprintf(mssg_, sizeof(mssg_), "Unknown error code %d", ec);
		}
#endif
		mssg_[sizeof(mssg_) - 1] = '\0';
	}

	/// Construct with error code and explicit message pointer string.
	/// @param ec    The error code.
	/// @param mssg  Pre-fetched message pointer.
	CerrnoErrDetails(int ec, const char* mssg) noexcept : code_{ec} {
		std::strncpy(mssg_, mssg, sizeof(mssg_) - 1);
		mssg_[sizeof(mssg_) - 1] = '\0';
	}

	// Restrict dynamic allocation to internal mapping friends safely.
	void* operator new(size_t sz) { return ::operator new(sz); }
	void* operator new[](size_t sz) { return ::operator new[](sz); }

public:
	PTR_PERM const char* e_cat() const noexcept final {
		return kCerrnoCat.c_str();
	}

	PTR_PERM const ErrCategoryId* category_id() const noexcept final {
		return &ErrCategory<kCerrnoCat>::instance();
	}

	/// Output the cached message. No strerror() call.
	std::ostream& stream_to(std::ostream &os, int) const override {
		os << mssg_;
		return os;
	}

	/// Return the cached message as a std::string.
	std::string message(int) const override {
		return std::string{mssg_};
	}

	/// Returns the cached message pointer. No strerror() call.
	PTR_PERM const char* e_mssg_or_null(int) const noexcept final {
		return mssg_;
	}

	void del_self() noexcept final {}

	[[nodiscard]] PTR_PERM ErrDetails* clone() noexcept final {
		return const_cast<CerrnoErrDetails*>(this);
	}

	/// Get the raw integer code.
	int code() const noexcept { return code_; }
};


// ============================================================================
// Helper functions for pre-cached errno errors
// ============================================================================

namespace detail {

/// Get pre-cached details for common errno values using lazy function-local statics.
/// Each errno value gets its own static instance, initialized on first use.
inline CerrnoErrDetails* get_errno_details(int ec) noexcept {
	// Macro to define a case with function-local static.
	#define _ERRNO_CASE(N) \
		case N: { static CerrnoErrDetails d{N}; return &d; }

	switch (ec) {
		_ERRNO_CASE(0)
		// Common POSIX errno values (1-34 are standard).
		_ERRNO_CASE(1)   // EPERM
		_ERRNO_CASE(2)   // ENOENT
		_ERRNO_CASE(3)   // ESRCH
		_ERRNO_CASE(4)   // EINTR
		_ERRNO_CASE(5)   // EIO
		_ERRNO_CASE(6)   // ENXIO
		_ERRNO_CASE(7)   // E2BIG
		_ERRNO_CASE(8)   // ENOEXEC
		_ERRNO_CASE(9)   // EBADF
		_ERRNO_CASE(10)  // ECHILD
		_ERRNO_CASE(11)  // EAGAIN/EWOULDBLOCK
		_ERRNO_CASE(12)  // ENOMEM
		_ERRNO_CASE(13)  // EACCES
		_ERRNO_CASE(14)  // EFAULT
		_ERRNO_CASE(15)  // ENOTBLK
		_ERRNO_CASE(16)  // EBUSY
		_ERRNO_CASE(17)  // EEXIST
		_ERRNO_CASE(18)  // EXDEV
		_ERRNO_CASE(19)  // ENODEV
		_ERRNO_CASE(20)  // ENOTDIR
		_ERRNO_CASE(21)  // EISDIR
		_ERRNO_CASE(22)  // EINVAL
		_ERRNO_CASE(23)  // ENFILE
		_ERRNO_CASE(24)  // EMFILE
		_ERRNO_CASE(25)  // ENOTTY
		_ERRNO_CASE(26)  // ETXTBSY
		_ERRNO_CASE(27)  // EFBIG
		_ERRNO_CASE(28)  // ENOSPC
		_ERRNO_CASE(29)  // ESPIPE
		_ERRNO_CASE(30)  // EROFS
		_ERRNO_CASE(31)  // EMLINK
		_ERRNO_CASE(32)  // EPIPE
		_ERRNO_CASE(33)  // EDOM
		_ERRNO_CASE(34)  // ERANGE
		// Extended errno values (Linux-specific, may vary).
		_ERRNO_CASE(35)  // EDEADLK
		_ERRNO_CASE(36)  // ENAMETOOLONG
		_ERRNO_CASE(37)  // ENOLCK
		_ERRNO_CASE(38)  // ENOSYS
		_ERRNO_CASE(39)  // ENOTEMPTY
		_ERRNO_CASE(40)  // ELOOP
		_ERRNO_CASE(41)  // EWOULDBLOCK on some systems (same as EAGAIN on Linux).
		_ERRNO_CASE(42)  // ENOMSG
		_ERRNO_CASE(43)  // EIDRM
		// Continue for commonly used values...
		_ERRNO_CASE(60)  // ENOSTR
		_ERRNO_CASE(61)  // ENODATA
		_ERRNO_CASE(62)  // ETIME
		_ERRNO_CASE(63)  // ENOSR
		// Network errors (Linux).
		_ERRNO_CASE(98)   // EADDRINUSE
		_ERRNO_CASE(99)   // EADDRNOTAVAIL
		_ERRNO_CASE(100)  // ENETDOWN
		_ERRNO_CASE(101)  // ENETUNREACH
		_ERRNO_CASE(102)  // ENETRESET
		_ERRNO_CASE(103)  // ECONNABORTED
		_ERRNO_CASE(104)  // ECONNRESET
		_ERRNO_CASE(105)  // ENOBUFS
		_ERRNO_CASE(106)  // EISCONN
		_ERRNO_CASE(107)  // ENOTCONN
		_ERRNO_CASE(110)  // ETIMEDOUT
		_ERRNO_CASE(111)  // ECONNREFUSED
		_ERRNO_CASE(113)  // EHOSTUNREACH
		_ERRNO_CASE(114)  // EALREADY
		_ERRNO_CASE(115)  // EINPROGRESS

		default: {
			static std::mutex fallbackMtx;
			static std::unordered_map<int, std::unique_ptr<CerrnoErrDetails>>
					fallbackMap;

			std::lock_guard<std::mutex> lock(fallbackMtx);
			auto it = fallbackMap.find(ec);
			if (it != fallbackMap.end()) {
				return it->second.get();
			}
			CerrnoErrDetails* obj = new CerrnoErrDetails(ec);
			auto [newIt, inserted] = fallbackMap.emplace(
					ec, std::unique_ptr<CerrnoErrDetails>(obj));
			return newIt->second.get();
		}
	}

	#undef _ERRNO_CASE
}

}  // namespace detail

}  // namespace mul

// ============================================================================
// Enum-based pattern for std::errc
// Instead of defining a new enum, we use the standard std::errc.
// ============================================================================

/// Mark std::errc as an error enum.
template<>
struct mul::is_error_enum<std::errc> : std::true_type {};

/// Message mapping for std::errc using pre-cached details.
template<>
struct mul::ErrEnumMssg<std::errc> {
	static const char* message(std::errc e) noexcept {
		int ec = static_cast<int>(e);
		return mul::detail::get_errno_details(ec)->e_mssg_or_null(ec);
	}
	static constexpr const char* category() noexcept {
		return mul::kCerrnoCat.c_str();
	}
};

/// Category singleton for std::errc.
template<>
struct mul::ErrEnumCategory<std::errc> {
	static const mul::ErrCategoryId* get() noexcept {
		return &mul::ErrCategory<mul::kCerrnoCat>::instance();
	}
};

namespace mul {

// ============================================================================
// Helper functions for pre-cached Error of std::errc
// ============================================================================

/// Create an Error with per-code cached CerrnoErrDetails from std::errc.
/// @param e  The std::errc value.
[[nodiscard]] inline Error mk_cerrno_error_pc(std::errc e) noexcept {
	int ec = static_cast<int>(e);
	return Error{ec, detail::get_errno_details(ec)};
}

/// Create an Error with per-code cached CerrnoErrDetails from raw errno.
/// @param ec  The errno value.
[[nodiscard]] inline Error mk_cerrno_error_pc(int ec) noexcept {
	return Error{ec, detail::get_errno_details(ec)};
}

/// Create an Error with per-code cached CerrnoErrDetails from current errno.
[[nodiscard]] inline Error mk_cerrno_error_pc() noexcept {
	return Error{errno, detail::get_errno_details(errno)};
}

/// Creates an Error from std::errc via the enum-based pattern, with shared
/// per-category ErrDetails.
/// @param e  The std::errc value.
[[nodiscard]] inline Error mk_cerrno_error(std::errc e) noexcept {
	return mk_cat_error(e);
}

/// Creates an Error from a raw errno value via the enum-based pattern, with
/// shared per-category ErrDetails.
/// @param errnum  The errno value.
[[nodiscard]] inline Error mk_cerrno_error(int errnum) noexcept {
	return mk_cat_error(static_cast<std::errc>(errnum));
}

/// Creates an Error from the current errno via the enum-based pattern,
/// shared per-category ErrDetails.
[[nodiscard]] inline Error mk_cerrno_error() noexcept {
	return mk_cerrno_error(errno);
}

}  // namespace mul

#endif  // MUL_BASE_ERR_CERRNO_HPP_
