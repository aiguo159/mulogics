/**
@file inspectable.hpp

Inspectable object interface and stream output helper.

@ingroup mulBase

*/

#ifndef MUL_BASE_OBJ_INSPECTABLE_HPP_
#define MUL_BASE_OBJ_INSPECTABLE_HPP_

#include <ostream>
#include <string>
#include <type_traits>

#include "mul/base/annotations.h"

namespace mul {

/// Base class to create class that can be "inspected" -- supports a stream
/// output function to dump data/state for inspection/debugging purposes.
class Inspectable {
	/// Use this for indentation when the output has multiple lines and
	/// indentation can make it more readable.
	inline static std::string indent_{"  "};

public:
	Inspectable() noexcept = default;

	static const std::string &indent() noexcept {
		return indent_;
	}

	static void set_indent(const std::string &id) {
		indent_ = id;
	}

	virtual ~Inspectable() = default;

	/// Output to output stream os;
	/// prefix each line with pfx (including the 1st line).
	/// Note: pfx is different from indent_; indent_ is internal to *this*
	/// class to show a hierarchy; pfx is necessitated by the "parent" object,
	/// possibly to better display the hierarchy of its child objects.
	virtual std::ostream &inspect(std::ostream &os, const std::string &pfx = "")
		const = 0;

	/// Output a short description about the object to os.
	virtual std::ostream &describe(std::ostream &os) const {
		os << "inspectable object";
		return os;
	}
};

/// Concept; subclass of Inspectable.
template<class T>
concept Inspectable_c = std::is_base_of_v<Inspectable, T>;

/// IO manipulator to simplify serialization to stream.
struct InspectOutput {
	const Inspectable &obj_;
	const std::string &pfx_;
	InspectOutput(const Inspectable &obj ARG_BORROW,
			const std::string &pfx = "" ARG_BORROW) noexcept
		: obj_{obj}, pfx_{pfx}
	{}

	inline std::ostream &out2os(std::ostream &os) const
	{
		return obj_.inspect(os, pfx_);
	}
};

}  // namespace mul

#endif  // MUL_BASE_OBJ_INSPECTABLE_HPP_
