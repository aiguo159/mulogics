/**
@file hex.hpp

@ingroup mulSio

Output numbers in hex format to output stream.

*/

#ifndef MUL_BASE_SIO_HEX_HPP_
#define MUL_BASE_SIO_HEX_HPP_

#include <concepts>
#include <iomanip>
#include <limits>
#include <ostream>

namespace mul {
// stream-based i/o.
namespace sio {

/// Prints the given char c into buf in hex -- the higher 4-bits of c must be 0.
inline void put_l4b_x(char *buf, unsigned char c)
{
	if (c < 10) {
		buf[0] = (char)(c + 48);  // 48 is value of ascii '0'.
	} else {
		buf[0] = (char)(c + 97 - 10);  // 97 is value of ascii 'a'.
	}
}

/// Prints the given char c into buf, in %02x format -- 0-filled hex of 2 bytes.
/// buf must have a size of >= 2.
inline void put_c_02x(char *buf, unsigned char c)
{
	put_l4b_x(buf + 1, c & 0xf);
	put_l4b_x(buf, (c >> 4));
}

/// IO manipulator to output a number in hex format.
/// Note: after this, output format stays at hex format.
/// Example:
/// \code{.cpp}
///  // Output 56789 in hex format with width of 6 and fill char of '0'.
///  std::cout << "0x" << mul::sio::hex<6> << 56789;
/// \endcode
template <int width = 0, char fill = '0'>
inline std::ostream& hex(std::ostream& os)
{
	return os << std::hex << std::setfill(fill) << std::setw(width);
}

/// IO manipulator to output a number in hex format; use for outputting a single
/// number. Output format will be restored after this.
/// Example:
/// \code{.cpp}
///  // Output 56789 in hex format with width of 6 and fill char of '0'.
///  std::cout << mul::sio::Hex1(5678, 6);
/// \endcode
template<std::integral T=int, char fill = '0'>
class Hex1 {
	static constexpr int kWIDTH = (std::numeric_limits<T>::digits + 1) >> 2;

	const T val_;
	const int width_;

public:
	explicit Hex1(const T &val, int width = kWIDTH) noexcept
		: val_{val}, width_{width}
	{}

	void output(std::ostream &os) const {
		std::ios_base::fmtflags flags = os.setf(
				std::ios_base::hex, std::ios_base::basefield);
		char fill_old = os.fill(fill);
		os << "0x" << std::setw(width_) << val_;
		os.fill(fill_old);
		os.setf(flags, std::ios_base::basefield);
	}
};

/** IO helper to output in hex format; use for outputting multiple numbers.
Use start() and end() methods to start and end hex format of an std::ostream.
Example:
\code{.cpp}
mul::sio::Hex hx;
std::cout << hx.start() << hx(12345) << ", " << hx(5678, 5) << ", " << hx.end();
\\ output:
\endcode
*/
class Hex {
	char fill_;
	char fill_old_;
	int width_;
	std::ios_base::fmtflags flags_old_;

	struct _Start {
		Hex &hx_;
		_Start(Hex &h) noexcept : hx_(h) {}
	};

	struct _End {
		Hex &hx_;
		_End(Hex &h) noexcept : hx_(h) {}
	};

	template<std::integral T>
	struct _Val {
		T val_;
		int width_;
		_Val(T v, int w) noexcept : val_(v), width_(w) {}
	};

	friend std::ostream& operator << (std::ostream &os, _Start s) {
		s.hx_.flags_old_ = os.setf(
				std::ios_base::hex, std::ios_base::basefield);
		s.hx_.fill_old_ = os.fill(s.hx_.fill_);
		return os;
	}

	friend std::ostream& operator << (std::ostream &os, _End e) {
		if (e.hx_.fill_old_ != 0) {
			os.fill(e.hx_.fill_old_);
			os.setf(e.hx_.flags_old_, std::ios_base::basefield);
		}
		return os;
	}

	template<std::integral T>
	friend std::ostream& operator << (std::ostream &os, const _Val<T> &v) {
		return os << "0x" << std::setw(v.width_) << v.val_;
	}

public:

	Hex(int width = 0, char fill = '0') noexcept
		: fill_(fill), fill_old_(0), width_(width)
	{}

	inline _Start start() noexcept { return _Start(*this); }

	inline _End end() noexcept { return _End(*this); }

	/// Outputs number v in hex format.
	template<std::integral T>
	inline _Val<T> operator () (T v) noexcept {
		return _Val<T>(v, width_);
	}

	/// Outputs number v in hex format with the given width.
	template<std::integral T>
	inline _Val<T> operator () (T v, int width) noexcept {
		return _Val<T>(v, width);
	}
};

/** Scoped hex output: IO helper to output in hex format within a closed scope.
Example:
\code{.cpp}
{
	mul::sio::ScHex hx(std::cout, 5);  // hex format takes effect.
	// Call the () operator to output the given number in hex.
	hx(12345) << ", ";
	// Call () operator with optional width.
	hx(56789, 5) << "\n";
}  // out of hex-output scope.
\endcode
*/
class ScHex {
	// Don't use {
	char fill_old_;
	int width_;
	std::ios_base::fmtflags flags_old_;
	std::ostream &os_;
	// } Don't use

public:
	ScHex(std::ostream &os, int width = 0, char fill = '0') noexcept
		: width_(width), os_(os)
	{
		flags_old_ = os.setf(std::ios_base::hex, std::ios_base::basefield);
		fill_old_ = os.fill(fill);
	}

	~ScHex() noexcept {
		os_.fill(fill_old_);
		os_.setf(flags_old_, std::ios_base::basefield);
	}

	/// Outputs number v in hex format.
	template<std::integral T>
	inline std::ostream& operator () (T v) {
		return os_ << "0x" << std::setw(width_) << v;
	}

	/// Outputs number v in hex format with the given width.
	template<std::integral T>
	inline std::ostream& operator () (T v, int width) {
		return os_ << "0x" << std::setw(width) << v;
	}
};

}  // namespace sio
}  // namespace mul

template <typename T, char fill>
inline std::ostream& operator << (
		std::ostream& os, const ::mul::sio::Hex1<T, fill>& val) {
	val.output(os);
	return os;
}

inline std::ostream& operator << (std::ostream &os, const ::mul::sio::ScHex &) {
	return os;
}

#endif  // MUL_BASE_SIO_HEX_HPP_
