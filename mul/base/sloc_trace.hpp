/**
@file sloc_trace.hpp

@ingroup mulBase

Source location trace storage implementations.

Three implementations with identical interface:
  1. SlocTrace       - std::list-based, dynamic, heap allocation per add
  2. SlocTraceFixed  - fixed-size array, zero allocation, max depth limit
  3. SlocTraceHybrid - fixed array + overflow list, zero alloc before hitting
    overflow.

Common interface:
  void add_loc(const std::source_location* loc)
  size_t size() const
  bool empty() const
  Ostream_t& trace(Ostream_t& os, std::string_view sep="\n") const
  Iterator support: begin(), end()

*/

#ifndef MUL_BASE_SLOC_TRACE_HPP_
#define MUL_BASE_SLOC_TRACE_HPP_

#include <array>
#include <concepts>
#include <cstdint>
#include <list>
#include <source_location>
#include <string_view>

#include "mul/base/sloc2os.hpp"

namespace mul {

/// Concept for source location trace types.
/// All SlocTrace implementations must satisfy this interface.
template<typename T>
concept SlocTrace_c = requires(T t, const T ct, const std::source_location* loc) {
	// Modifiers
	{ t.add_loc(loc) };

	// Observers
	{ ct.size() } -> std::convertible_to<size_t>;
	{ ct.empty() } -> std::convertible_to<bool>;

	// Iteration
	{ ct.begin() };
	{ ct.end() };
};

/// Output trace locations to a stream using iterators.
/// Works with any type satisfying SlocTrace_c.
/// @tparam Ostream_t  Output stream type.
/// @tparam Sloc2Os    Formatter for source_location (default: SlocFileLine<>).
template<class Ostream_t, class Sloc2Os=SlocFileLine<>, SlocTrace_c Trace_t>
Ostream_t& sloc_trace(const Trace_t& tr, Ostream_t& os,
		std::string_view sep="\n") {
	for (const auto* loc : tr) {
		os << Sloc2Os{*loc} << sep;
	}
	return os;
}

/// Source location trace using std::list.
/// - Dynamic growth, no depth limit
/// - One heap allocation per add_loc()
/// - Poor cache locality
class SlocTrace {
	std::list<const std::source_location *> trace_;

public:
	using iterator = std::list<const std::source_location*>::const_iterator;

	SlocTrace() = default;
	SlocTrace(const SlocTrace&) = default;
	SlocTrace(SlocTrace&&) = default;
	SlocTrace& operator=(const SlocTrace&) = default;
	SlocTrace& operator=(SlocTrace&&) = default;

	/// @brief Add a source location to the trace.
	/// @param loc MUST point to a permanent std::source_location object.
	inline void add_loc(const PTR_PERM std::source_location *loc) {
		trace_.push_back(loc);
	}

	inline size_t size() const noexcept { return trace_.size(); }
	inline bool empty() const noexcept { return trace_.empty(); }

	inline iterator begin() const noexcept { return trace_.begin(); }
	inline iterator end() const noexcept { return trace_.end(); }

	template<class Ostream_t, class Sloc2Os=SlocFileLine<>>
	Ostream_t &trace(Ostream_t &os, std::string_view sep="\n") const {
		return sloc_trace<Ostream_t, Sloc2Os>(*this, os, sep);
	}
};


/// Source location trace using fixed-size array.
/// - Zero heap allocation
/// - Excellent cache locality
/// - Fixed maximum depth (silently drops excess locations)
/// @tparam MaxDepth  Maximum number of trace locations to store.
template<size_t MaxDepth = 8>
class SlocTraceFixed {
	std::array<const std::source_location*, MaxDepth> slots_{};
	uint8_t count_ = 0;

public:
	/// Simple iterator over the stored locations.
	class iterator {
		const std::source_location* const* ptr_;
	public:
		using iterator_category = std::forward_iterator_tag;
		using value_type = const std::source_location*;
		using difference_type = std::ptrdiff_t;
		using pointer = const std::source_location* const*;
		using reference = const std::source_location* const&;

		explicit iterator(pointer p) noexcept : ptr_{p} {}
		reference operator*() const noexcept { return *ptr_; }
		pointer operator->() const noexcept { return ptr_; }
		iterator& operator++() noexcept { ++ptr_; return *this; }
		iterator operator++(int) noexcept {
			auto tmp = *this;
			++ptr_;
			return tmp;
		}
		bool operator==(const iterator& o) const noexcept {
			return ptr_ == o.ptr_;
		}
		bool operator!=(const iterator& o) const noexcept {
			return ptr_ != o.ptr_;
		}
	};

	SlocTraceFixed() = default;
	SlocTraceFixed(const SlocTraceFixed&) = default;
	SlocTraceFixed(SlocTraceFixed&&) = default;
	SlocTraceFixed& operator=(const SlocTraceFixed&) = default;
	SlocTraceFixed& operator=(SlocTraceFixed&&) = default;

    /// @brief Add a source location to the trace.
	/// @param loc MUST point to a permanent std::source_location object.
	inline void add_loc(const std::source_location* loc) noexcept {
		if (count_ < MaxDepth) {
			slots_[count_++] = loc;
		}
		// Silently drop if full. Could alternatively replace last slot.
	}

	inline size_t size() const noexcept { return count_; }
	inline bool empty() const noexcept { return count_ == 0; }
	inline bool full() const noexcept { return count_ >= MaxDepth; }
	static constexpr size_t max_size() noexcept { return MaxDepth; }

	inline iterator begin() const noexcept { return iterator{slots_.data()}; }
	inline iterator end() const noexcept { return iterator{slots_.data() + count_}; }

	template<class Ostream_t, class Sloc2Os=SlocFileLine<>>
	Ostream_t& trace(Ostream_t& os, std::string_view sep="\n") const {
		return sloc_trace<Ostream_t, Sloc2Os>(*this, os, sep);
	}
};


/// Source location trace using fixed array with overflow to list.
/// - Zero heap allocation for typical traces (≤ InlineDepth)
/// - Falls back to heap allocation only when exceeded
/// - Good cache locality for common case
/// @tparam InlineDepth  Number of inline slots before overflow.
template<size_t InlineDepth = 8>
class SlocTraceHybrid {
	std::array<const std::source_location*, InlineDepth> slots_{};
	uint8_t inlineCount_ = 0;
	std::list<const std::source_location*>* overflow_ = nullptr;

public:
	/// Iterator that traverses inline slots then overflow list.
	class iterator {
		const SlocTraceHybrid* parent_;
		size_t idx_;  // 0..inlineCount-1 for inline, then overflow

		using overflow_iter = std::list<const std::source_location*>::const_iterator;
		mutable overflow_iter overflowIt_;
		mutable bool inOverflow_ = false;

	public:
		using iterator_category = std::forward_iterator_tag;
		using value_type = const std::source_location*;
		using difference_type = std::ptrdiff_t;
		using pointer = const std::source_location* const*;
		using reference = const std::source_location*;

		iterator(const SlocTraceHybrid* p, size_t idx) noexcept
			: parent_{p}, idx_{idx}
		{
			if (idx_ >= parent_->inlineCount_ && parent_->overflow_) {
				inOverflow_ = true;
				if (idx_ == parent_->size()) {
					overflowIt_ = parent_->overflow_->end();
				} else {
					overflowIt_ = parent_->overflow_->begin();
					size_t skip = idx_ - parent_->inlineCount_;
					for (size_t i = 0; i < skip; ++i) {
						++overflowIt_;
					}
				}
			}
		}

		reference operator*() const noexcept {
			if (idx_ < parent_->inlineCount_) {
				return parent_->slots_[idx_];
			}
			return *overflowIt_;
		}

		iterator& operator++() noexcept {
			++idx_;
			if (inOverflow_) {
				++overflowIt_;
			} else if (idx_ >= parent_->inlineCount_ && parent_->overflow_) {
				inOverflow_ = true;
				overflowIt_ = parent_->overflow_->begin();
			}
			return *this;
		}

		iterator operator++(int) noexcept {
			auto tmp = *this;
			++(*this);
			return tmp;
		}

		bool operator==(const iterator& o) const noexcept {
			return idx_ == o.idx_;
		}
		bool operator!=(const iterator& o) const noexcept {
			return idx_ != o.idx_;
		}
	};

	SlocTraceHybrid() = default;

	~SlocTraceHybrid() {
		delete overflow_;
	}

	SlocTraceHybrid(const SlocTraceHybrid& other)
		: slots_{other.slots_}, inlineCount_{other.inlineCount_}
	{
		if (other.overflow_) {
			overflow_ = new std::list<const std::source_location*>(*other.overflow_);
		}
	}

	SlocTraceHybrid(SlocTraceHybrid&& other) noexcept
		: slots_{other.slots_}, inlineCount_{other.inlineCount_},
		  overflow_{other.overflow_}
	{
		other.overflow_ = nullptr;
		other.inlineCount_ = 0;
	}

	SlocTraceHybrid& operator=(const SlocTraceHybrid& other) {
		if (this != &other) {
			slots_ = other.slots_;
			inlineCount_ = other.inlineCount_;
			delete overflow_;
			if (other.overflow_) {
				overflow_ = new std::list<const std::source_location*>(
						*other.overflow_);
			} else {
				overflow_ = nullptr;
			}
		}
		return *this;
	}

	SlocTraceHybrid& operator=(SlocTraceHybrid&& other) noexcept {
		if (this != &other) {
			slots_ = other.slots_;
			inlineCount_ = other.inlineCount_;
			delete overflow_;
			overflow_ = other.overflow_;
			other.overflow_ = nullptr;
			other.inlineCount_ = 0;
		}
		return *this;
	}

	inline void add_loc(const std::source_location* loc) {
		if (inlineCount_ < InlineDepth) {
			slots_[inlineCount_++] = loc;
		} else {
			if (!overflow_) {
				overflow_ = new std::list<const std::source_location*>();
			}
			overflow_->push_back(loc);
		}
	}

	inline size_t size() const noexcept {
		return inlineCount_ + (overflow_ ? overflow_->size() : 0);
	}

	inline bool empty() const noexcept { return inlineCount_ == 0; }

	/// Returns true if all locations fit in inline storage.
	inline bool is_inline() const noexcept { return overflow_ == nullptr; }

	static constexpr size_t inline_capacity() noexcept { return InlineDepth; }

	inline iterator begin() const noexcept { return iterator{this, 0}; }
	inline iterator end() const noexcept { return iterator{this, size()}; }

	template<class Ostream_t, class Sloc2Os=SlocFileLine<>>
	Ostream_t& trace(Ostream_t& os, std::string_view sep="\n") const {
		return sloc_trace<Ostream_t, Sloc2Os>(*this, os, sep);
	}
};

// Static assertions to verify all implementations satisfy the concept
static_assert(SlocTrace_c<SlocTrace>);
static_assert(SlocTrace_c<SlocTraceFixed<8>>);
static_assert(SlocTrace_c<SlocTraceHybrid<8>>);

}  // namespace mul

#endif  // MUL_BASE_SLOC_TRACE_HPP_
