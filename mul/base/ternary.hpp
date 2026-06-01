/**
@file ternary.hpp

@ingroup mulBase

Ternary search tree implementation for prefix-aware key lookup.
Supports insertion and search using `std::ranges::input_range` keys,
including full-match and longest-prefix-match queries.

*/

#ifndef MUL_BASE_TERNARY_HPP_
#define MUL_BASE_TERNARY_HPP_

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <ostream>
#include <ranges>
#include <utility>

#include "mul/base/_int/log.hpp"
#include "mul/base/defs.hpp"

namespace mul {

namespace ternary {

	struct InNode {
		// This must be the first member.
		InNode *pEqNode_;
		InNode *pLeftNode_;
		InNode *pRightNode_;

		uint32_t cSplit_  :8;

		uint32_t nKeyLen_ :24;

		/// Flag to indicate this node is a key.
		uint32_t isKey_  :8;

		uint32_t nDepth_ :24;

		InNode(uint8_t cSplit = 0, uint32_t nKeyLen = 0,
				uint32_t nDepth = 0, bool key = false)
				: pEqNode_(nullptr), pLeftNode_(nullptr), pRightNode_(nullptr),
					cSplit_(cSplit), nKeyLen_(nKeyLen), isKey_(key),
					nDepth_(nDepth)
		{}

		InNode(const InNode &nx, bool key = false) : pEqNode_(nx.pEqNode_),
				pLeftNode_(nx.pLeftNode_), pRightNode_(nx.pRightNode_),
				cSplit_(nx.cSplit_), nKeyLen_(nx.nKeyLen_), isKey_(key),
				nDepth_(nx.nDepth_)
		{}

		bool is_key() const {
			return isKey_;
		}
	};

	template <typename Data_t = void *>
	struct KeyNode : public InNode {
		Data_t data_;

		template<class ... Types>
		explicit KeyNode(const InNode &nx, Types&& ... args)
			: InNode{nx, true}, data_{std::forward<Types>(args)...}
		{}
	};

}  // namespace ternary

/// Ternary search tree storing keys as character-by-character split nodes.
///
/// Each node stores one split byte and 3 links:
/// - left: smaller split byte
/// - equal: next byte in the same key
/// - right: greater split byte
///
/// Key nodes extend inner nodes with user payload `Data_t`.
/// Search APIs support both full match and longest-prefix match.
///
/// @tparam Data_t value type stored on terminal key nodes.
/// @tparam Alloc_t allocator type for key nodes; inner-node allocator is
///   rebound from `Alloc_t` via `std::allocator_traits`.
///
/// Usage example:
/// @code
/// mul::TernaryTree<int> tr;
/// bool isNew = false;
///
/// // Insert keys using any input_range (std::string_view here).
/// tr.insert(std::string_view{"abc"}, &isNew, false, 101);
/// tr.insert(std::string_view{"abd"}, &isNew, false, 202);
///
/// // Full/longest-prefix search.
/// mul::TernaryTree<int>::InNode_t *matchedNode = nullptr;
/// auto *k1 = tr.search(std::string_view{"abd"}, &matchedNode); // full match
/// auto *k2 = tr.search(std::string_view{"abde"}, &matchedNode); // prefix match
///
/// // Full-match only helper.
/// auto *k3 = tr.find(std::string_view{"abc"});
/// @endcode
template <typename Data_t = void *,
		class Alloc_t = std::allocator<ternary::KeyNode<Data_t>>>
class TernaryTree {
public:

	using InNode_t = ternary::InNode;

	using KeyNode_t = ternary::KeyNode<Data_t>;

	/// How the tree is packed.
	enum class PackType {
		/// Not packed -- each node has been allocated individually.
		none = 0,
		/// The whole tree has been packed into a single memory block.
		whole,
		/// All nodes has been packed together.
		nodes
	};

	/// How payload data is used when creating packed key nodes.
	enum class PackNodeCreate {
		/// Copy payload data into packed key nodes.
		copy,
		/// Move payload data into packed key nodes.
		move
	};

	/// Alignment policy for packed node storage.
	enum class PackAlignment {
		/// Use natural node alignment.
		default_ = 0,
		/// Align packed storage to at least 32 bytes.
		bytes32,
		/// Align packed storage to at least 64 bytes.
		bytes64,
		/// Align packed storage to the standard cache-line interference hint.
		cacheline
	};

private:
	// Inner-node allocator.
	using InnerAlloc_t = typename std::allocator_traits<Alloc_t>::template
			rebind_alloc<InNode_t>;

	// Key-node allocator.
	using KeyAlloc_t = Alloc_t;
	using KeyAllocTraits_t = std::allocator_traits<KeyAlloc_t>;
	using InnerAllocTraits_t = std::allocator_traits<InnerAlloc_t>;

	KeyAlloc_t keyAlloc_;
	InnerAlloc_t innerAlloc_;

	std::size_t packedAlign_ = 0;

	// The root of the tree.
	InNode_t *pRootNode_ = nullptr;
	// Total number of nodes; including key nodes.
	int nodeCnt_ = 0;
	// Total number of key nodes.
	int keyCnt_ = 0;
	// Length of the shortest key.
	unsigned int minKeyLen_ = std::numeric_limits<unsigned int>::max();
	// Length of the longest key.
	unsigned int maxKeyLen_ = 0;

	// How tree nodes are packed.
	PackType pack_ = PackType::none;

public:
	template<class ... Types>
	explicit TernaryTree(Types&&... args)
		: keyAlloc_{std::forward<Types>(args)...}, innerAlloc_{keyAlloc_}
	{}

	TernaryTree(const TernaryTree &) = delete;
	TernaryTree &operator=(const TernaryTree &) = delete;
	TernaryTree(TernaryTree &&) = delete;
	TernaryTree &operator=(TernaryTree &&) = delete;

	~TernaryTree() {
		if (pack_ == PackType::none) {
			free_sub_tree(pRootNode_);
		} else if (pack_ == PackType::nodes) {
			release_packed_nodes();
		} else {
			destroy_packed_sub_tree_(pRootNode_);
		}
	}

	inline bool is_packed() const {
		return pack_ != PackType::none;
	}

	inline PackType packed() const {
		return pack_;
	}

	template<std::ranges::input_range Rng_t, class ... Types>
	KeyNode_t *insert(Rng_t &&key, bool *isNew,
			bool replace = false, Types&& ... args)
	{
		if (pack_ != PackType::none) {
			// Once a tree is packed, it is read-only.
			return nullptr;
		}

		auto it = std::ranges::begin(key);
		auto end = std::ranges::end(key);
		if (it == end) { return nullptr; }

		InNode_t **ppNode = &pRootNode_;
		InNode_t *pNode = pRootNode_;
		unsigned int iPos = 0;
		uint32_t depth = 0;
		uint8_t cx = static_cast<uint8_t>(*it);
		++it;

		if (isNew != nullptr) { *isNew = false; }
		while (pNode != nullptr) {
			int nDiff = cx - pNode->cSplit_;
			if (nDiff == 0) {
				if (it == end) {
					if (pNode->is_key()) {
						if (replace) {
							KeyNode_t *kn = static_cast<KeyNode_t*>(pNode);
							kn->data_.~Data_t();
							new (&kn->data_) Data_t(
									std::forward<Types>(args)...);
						}
						return static_cast<KeyNode_t*>(pNode);
					} else {
						// Node is not a key, need to insert a key node in
						// its place.
						KeyNode_t *px = KeyAllocTraits_t::allocate(keyAlloc_, 1);
						try {
							KeyAllocTraits_t::construct(keyAlloc_, px,
									*pNode, std::forward<Types>(args)...);
						} catch (...) {
							KeyAllocTraits_t::deallocate(keyAlloc_, px, 1);
							throw;
						}
						_update_key_len(px->nKeyLen_);
						*ppNode = px;
						InnerAllocTraits_t::destroy(innerAlloc_, pNode);
						InnerAllocTraits_t::deallocate(innerAlloc_, pNode, 1);
						if (isNew != nullptr) { *isNew = true; }
						return px;
					}
				}
				++iPos;
				cx = static_cast<uint8_t>(*it);
				++it;
				ppNode = &(pNode->pEqNode_);
			} else {
				if (nDiff < 0) {
					ppNode = &(pNode->pLeftNode_);
				} else {
					ppNode = &(pNode->pRightNode_);
				}
			}
			depth = pNode->nDepth_;
			pNode = *ppNode;
		}

		InNode_t **ppLast = ppNode;
		try {
			for (;;) {
				const unsigned int keyLen = iPos + 1;
				const uint32_t nodeDepth = depth + 1;
				if (it == end) {
					KeyNode_t *kn = KeyAllocTraits_t::allocate(keyAlloc_, 1);
					_MDBG_DBG( () << "k-n: " << iPos << ": " << (void*)kn
							<< " <- parent: " << (void*)ppNode );
					try {
						KeyAllocTraits_t::construct(keyAlloc_, kn,
								InNode_t{cx, keyLen, nodeDepth, true},
								std::forward<Types>(args)...);
					} catch (...) {
						KeyAllocTraits_t::deallocate(keyAlloc_, kn, 1);
						throw;
					}
					*ppNode = kn;
					pNode = kn;
					++nodeCnt_;
					++keyCnt_;
					if (isNew != nullptr) { *isNew = true; }
					_update_key_len(pNode->nKeyLen_);
					_MDBG_DBG( () << ": " << pNode->nKeyLen_ << ", " << nodeCnt_
							<< ", " << pNode->isKey_ );
					return static_cast<KeyNode_t*>(pNode);
				} else {
					InNode_t *in = InnerAllocTraits_t::allocate(innerAlloc_, 1);
					_MDBG_DBG( () << "i-n: " << iPos <<  ": " << (void*)in
							<< " <- parent: " << (void*)ppNode );
					try {
						InnerAllocTraits_t::construct(innerAlloc_, in,
								InNode_t{cx, keyLen, nodeDepth, false});
					} catch (...) {
						InnerAllocTraits_t::deallocate(innerAlloc_, in, 1);
						throw;
					}
					*ppNode = in;
					pNode = in;
					++nodeCnt_;
					cx = static_cast<uint8_t>(*it);
					++it;
					iPos = keyLen;
					depth = nodeDepth;
				}
				_MDBG_DBG( () << ": " << pNode->nKeyLen_ << ", " << nodeCnt_
						<< ", " << pNode->isKey_ );
				ppNode = &(pNode->pEqNode_);
			}
		} catch (...) {
			_rewind(ppLast);
			throw;
		}
	}

	template<class Fn_t>
	inline void traverse_key_pre(Fn_t fn) {
		traverse_key_pre(pRootNode_, fn);
	}

	template<class Fn_t>
	inline void traverse_all_pre(Fn_t fn) {
		traverse_all_pre(pRootNode_, fn);
	}

	template<class Ostream_t>
	inline void print_all_pre(Ostream_t &os) {
		print_all_pre(os, false, ObjOut2Ostream<Ostream_t>{});
	}

	template<class Ostream_t>
	inline void print_all_pre(Ostream_t &os, bool prntData) {
		print_all_pre(os, prntData, ObjOut2Ostream<Ostream_t>{});
	}

	template<class Ostream_t, class DataOut_t>
	inline void print_all_pre(Ostream_t &os, DataOut_t dataOut) {
		print_all_pre(os, true, dataOut);
	}

	template<class Ostream_t, class DataOut_t>
	inline void print_all_pre(Ostream_t &os, bool prntData, DataOut_t dataOut) {
		traverse_all_pre([&os, prntData, &dataOut](const InNode_t *pn) {
			char c = (char)pn->cSplit_;
			os << (void*)pn << ": '" << ((c >= 32 && c < 127) ? c : '.')
					<< "' (" << pn->cSplit_ << "), " << pn->nDepth_
					<< ", " << pn->nKeyLen_ <<", " << pn->is_key()
					<< ": " << (void*)pn->pLeftNode_ << ", "
					<< (void*)pn->pEqNode_ << ", " << (void*)pn->pRightNode_;
			if (prntData && pn->is_key()) {
				os << " : ";
				dataOut(os, (static_cast<const KeyNode_t*>(pn))->data_);
			}
			os << "\n";
		});
	}

	template<class Ostream_t>
	inline void print_key_pre(Ostream_t &os) {
		print_key_pre(os, false, ObjOut2Ostream<Ostream_t>{});
	}

	template<class Ostream_t>
	inline void print_key_pre(Ostream_t &os, bool prntData) {
		print_key_pre(os, prntData, ObjOut2Ostream<Ostream_t>{});
	}

	template<class Ostream_t, class DataOut_t>
	inline void print_key_pre(Ostream_t &os, DataOut_t dataOut) {
		print_key_pre(os, true, dataOut);
	}

	template<class Ostream_t, class DataOut_t>
	inline void print_key_pre(Ostream_t &os, bool prntData, DataOut_t dataOut) {
		traverse_key_pre([&os, prntData, &dataOut](const KeyNode_t *pn) {
			char c = (char)pn->cSplit_;
			os << (void*)pn << ": '" << ((c >= 32 && c < 127) ? c : '.')
					<< "' (" << pn->cSplit_ << "), " << pn->nDepth_
					<< ", " << pn->nKeyLen_
					<< ": " << (void*)pn->pLeftNode_ << ", "
					<< (void*)pn->pEqNode_ << ", " << (void*)pn->pRightNode_;
			if (prntData) {
				os << " : ";
				dataOut(os, pn->data_);
			}
			os << "\n";
		});
	}

	/// @returns root node of the tree.
	InNode_t *root() {
		return pRootNode_;
	}

	/// Searches for key that matches sKey or a prefix of sKey, starting from
	/// tree node pNode.
	/// @param p2Node: location to store pointer to the inner tree node that
	///   matches the complete key if there is match, nullptr otherwise.
	/// @return key node that matches sKey or a prefix of sKey, or nullptr if
	///   there is no match. When return is not null, (1) if it equals to
	///   *p2Node, then this is a full match; (2) if they are not equal
	///   (*p2Node may be null), then this is only a prefix match.
	/// This function can be used to do incremental searches.
	template<std::ranges::input_range Rng_t>
	KeyNode_t *search(InNode_t *pNode, Rng_t &&sKey, InNode_t **p2Node)
	{
		auto it = std::ranges::begin(sKey);
		auto end = std::ranges::end(sKey);
		if (it == end) { return nullptr; }

		KeyNode_t *lastKey = nullptr;
		int diff;
		uint8_t ch = static_cast<uint8_t>(*it);
		++it;
		DBG_ONLY(unsigned int pos = 0);
		while (pNode) {
			_MDBG_DBG( () << pos << ": " << ch << (void*)pNode
					<< ", " << pNode->isKey_ );
			if ((diff = ch - pNode->cSplit_) == 0) {
				// This node matches.
				if (pNode->isKey_) {
					lastKey = static_cast<KeyNode_t*>(pNode);
				}

				DBG_ONLY(++pos);
				if (it == end) {  // End of search key.
					*p2Node = pNode;
					return lastKey;
				}

				ch = static_cast<uint8_t>(*it);
				++it;
				pNode = pNode->pEqNode_;
			} else if (diff < 0) {
				pNode = pNode->pLeftNode_;
			} else {
				pNode = pNode->pRightNode_;
			}
		}
		*p2Node = nullptr;
		return lastKey;
	}

	/// Searches for key that matches key or a prefix of sKey, starting from root.
	/// @param p2Node: location to store pointer to the inner tree node that
	///   matches the complete key if there is match, nullptr otherwise.
	/// @return key node that matches sKey or a prefix of sKey, or nullptr if
	///   there is no match. When return is not null, (1) if it equals to
	///   *p2Node, then this is a full match; (2) if they are not equal
	///   (*p2Node may be null), then this is only a prefix match. In the latter
	///   case, the returned key node is the longest match.
	/// This function can be used to do incremental searches.
	template<std::ranges::input_range Rng_t>
	KeyNode_t *search(Rng_t &&sKey, InNode_t **p2Node) {
		return search(pRootNode_, sKey, p2Node);
	}

	/// Searches for sKey.
	/// @return key node that matches sKey, or nullptr if there is no match.
	template<std::ranges::input_range Rng_t>
	KeyNode_t *find(Rng_t &&sKey) {
		InNode_t *pNode;
		KeyNode_t *pM = search(pRootNode_, sKey, &pNode);
		if ((pM != nullptr) && (static_cast<InNode_t*>(pM) == pNode)) {
			return pM;
		}
		return nullptr;
	}

	/// Searches for the next node that matches c.
	/// @param pNode: starting node.
	/// @return the node matching c, nullptr if there is no match.
	InNode_t* search_next(InNode_t *pNode, char c)
	{
		int nDiff;
		while (pNode) {
			if ((nDiff = (uint8_t)c - pNode->cSplit_) == 0) {
				return pNode;
			} else if (nDiff < 0) {
				pNode = pNode->pLeftNode_;
			} else {
				pNode = pNode->pRightNode_;
			}
		}
		return nullptr;
	}

	/// Searches for key node matching c as the last char.
	/// @param pNode: starting node.
	/// @return key node matching c, nullptr if there is no match.
	KeyNode_t* search_last(InNode_t *pNode, char c)
	{
		pNode = search_next(pNode, c);
		if (pNode && pNode->is_key()) {
			return static_cast<KeyNode_t*>(pNode);
		} else {
			return nullptr;
		}
	}

	/// Packs this tree's nodes in place; by default payloads are moved because
	/// the source tree is rebuilt into packed storage and remains the same object.
	template<PackNodeCreate create = PackNodeCreate::move>
	bool pack_nodes(PackAlignment alignment = PackAlignment::default_) {
		if (pack_ != PackType::none) { return true; }

		return pack_nodes_as<create>(PackType::nodes, alignment);
	}

	/// Creates a separate packed tree; by default payloads are copied so the
	/// source tree remains fully usable with unchanged payload values.
	template<PackNodeCreate create = PackNodeCreate::copy>
	TernaryTree<Data_t, Alloc_t> *pack_whole(
			PackAlignment alignment = PackAlignment::default_) {
		std::size_t nodeAlign = pack_alignment_size(alignment);
		std::size_t nodeBytes = packed_nodes_bytes_(pRootNode_, nodeAlign);
		std::size_t nodeOff = align_up_(sizeof(TernaryTree), nodeAlign);
		std::size_t blockBytes = nodeOff + nodeBytes;
		std::size_t blockAlign = packed_whole_align_(alignment);
		void *block = ::operator new(blockBytes, std::align_val_t{blockAlign});

		auto *tr = new (block) TernaryTree<Data_t, Alloc_t>(keyAlloc_);
		tr->nodeCnt_ = nodeCnt_;
		tr->keyCnt_ = keyCnt_;
		tr->minKeyLen_ = minKeyLen_;
		tr->maxKeyLen_ = maxKeyLen_;
		tr->packedAlign_ = blockAlign;
		if (nodeBytes == 0) {
			tr->pack_ = PackType::whole;
			return tr;
		}
		char *nodeMem = static_cast<char*>(block) + nodeOff;
		std::size_t off = 0;
		tr->pRootNode_ = tr->template clone_to_packed_<create>(pRootNode_,
				nodeMem, off, nodeAlign);
		tr->pack_ = PackType::whole;
		return tr;
	}

	static void destroy_packed_whole(TernaryTree *tr) {
		if (tr == nullptr) { return; }
		std::size_t align = tr->packedAlign_;
		tr->~TernaryTree();
		::operator delete(tr, std::align_val_t{align});
	}

	static constexpr std::size_t pack_alignment_size(
			PackAlignment alignment) noexcept {
		std::size_t requested = 0;
		switch (alignment) {
		case PackAlignment::default_:
			requested = natural_packed_align_();
			break;
		case PackAlignment::bytes32:
			requested = 32;
			break;
		case PackAlignment::bytes64:
			requested = 64;
			break;
		case PackAlignment::cacheline:
			requested = cacheline_align_();
			break;
		}
		return ceil_power2_(max_(requested, natural_packed_align_()));
	}

private:
	static constexpr std::size_t max_(std::size_t x, std::size_t y) noexcept {
		return x > y ? x : y;
	}

	static constexpr std::size_t natural_packed_align_() noexcept {
		return max_(alignof(KeyNode_t), alignof(InNode_t));
	}

	static constexpr std::size_t cacheline_align_() noexcept {
#if defined(__GCC_DESTRUCTIVE_SIZE)
		return __GCC_DESTRUCTIVE_SIZE;
#elif defined(__cpp_lib_hardware_interference_size) && !defined(__GNUC__)
		return std::hardware_destructive_interference_size;
#else
		return 64;
#endif
	}

	static constexpr std::size_t packed_whole_align_(
			PackAlignment alignment) noexcept {
		std::size_t nodeAlign = pack_alignment_size(alignment);
		return max_(alignof(TernaryTree), nodeAlign);
	}

	static constexpr std::size_t ceil_power2_(std::size_t v) noexcept {
		std::size_t p2 = 1;
		while (p2 < v) { p2 <<= 1; }
		return p2;
	}

	static constexpr std::size_t align_up_(std::size_t off,
			std::size_t align) noexcept {
		return (off + align - 1) & ~(align - 1);
	}

	static std::size_t packed_node_size_(const InNode_t *pn) noexcept {
		return pn->is_key() ? sizeof(KeyNode_t) : sizeof(InNode_t);
	}

	static std::size_t packed_node_align_(const InNode_t *pn) noexcept {
		return pn->is_key() ? alignof(KeyNode_t) : alignof(InNode_t);
	}

	static std::size_t packed_node_align_(const InNode_t *pn,
			std::size_t packAlign) noexcept {
		return max_(packed_node_align_(pn), packAlign);
	}

	static void add_packed_node_bytes_(const InNode_t *pn,
			std::size_t &bytes, std::size_t packAlign) noexcept {
		if (!pn) { return; }
		bytes = align_up_(bytes, packed_node_align_(pn, packAlign));
		bytes += packed_node_size_(pn);
		add_packed_node_bytes_(pn->pLeftNode_, bytes, packAlign);
		add_packed_node_bytes_(pn->pEqNode_, bytes, packAlign);
		add_packed_node_bytes_(pn->pRightNode_, bytes, packAlign);
	}

	static std::size_t packed_nodes_bytes_(const InNode_t *root,
			std::size_t packAlign = natural_packed_align_()) noexcept {
		std::size_t bytes = 0;
		add_packed_node_bytes_(root, bytes, packAlign);
		return bytes;
	}

	template<PackNodeCreate create>
	InNode_t *clone_to_packed_(InNode_t *src, char *mem,
			std::size_t &off, std::size_t packAlign) {
		if (!src) { return nullptr; }

		off = align_up_(off, packed_node_align_(src, packAlign));
		InNode_t *dst = reinterpret_cast<InNode_t*>(mem + off);
		off += packed_node_size_(src);

		if (src->is_key()) {
			KeyNode_t *srcKey = static_cast<KeyNode_t*>(src);
			if constexpr (create == PackNodeCreate::move) {
				new (dst) KeyNode_t(*src, std::move(srcKey->data_));
			} else {
				new (dst) KeyNode_t(*src, srcKey->data_);
			}
		} else {
			new (dst) InNode_t(*src, false);
		}

		dst->pLeftNode_ = clone_to_packed_<create>(src->pLeftNode_, mem, off,
				packAlign);
		dst->pEqNode_ = clone_to_packed_<create>(src->pEqNode_, mem, off,
				packAlign);
		dst->pRightNode_ = clone_to_packed_<create>(src->pRightNode_, mem, off,
				packAlign);
		return dst;
	}

	void destroy_packed_sub_tree_(InNode_t *pn) noexcept {
		if (!pn) { return; }
		destroy_packed_sub_tree_(pn->pLeftNode_);
		destroy_packed_sub_tree_(pn->pEqNode_);
		destroy_packed_sub_tree_(pn->pRightNode_);
		if (pn->is_key()) {
			static_cast<KeyNode_t*>(pn)->~KeyNode_t();
		} else {
			pn->~InNode_t();
		}
	}

	void release_packed_nodes() noexcept {
		if (pRootNode_ != nullptr) {
			destroy_packed_sub_tree_(pRootNode_);
			::operator delete(pRootNode_, std::align_val_t{packedAlign_});
		}
		packedAlign_ = 0;
		pRootNode_ = nullptr;
	}

	template<PackNodeCreate create>
	bool pack_copy_from(InNode_t *root, PackType packType,
			PackAlignment alignment) {
		std::size_t nodeAlign = pack_alignment_size(alignment);
		std::size_t bytes = packed_nodes_bytes_(root, nodeAlign);
		if (bytes == 0) {
			pack_ = packType;
			return true;
		}

		void *mem = ::operator new(bytes, std::align_val_t{nodeAlign});
		std::size_t off = 0;
		pRootNode_ = clone_to_packed_<create>(root, static_cast<char*>(mem), off,
				nodeAlign);
		packedAlign_ = nodeAlign;
		pack_ = packType;
		return true;
	}

	template<PackNodeCreate create>
	bool pack_nodes_as(PackType packType, PackAlignment alignment) {
		InNode_t *oldRoot = pRootNode_;
		const int oldNodeCnt = nodeCnt_;
		const int oldKeyCnt = keyCnt_;
		const unsigned int oldMinKeyLen = minKeyLen_;
		const unsigned int oldMaxKeyLen = maxKeyLen_;

		if (!pack_copy_from<create>(oldRoot, packType, alignment)) {
			return false;
		}

		free_sub_tree(oldRoot);
		nodeCnt_ = oldNodeCnt;
		keyCnt_ = oldKeyCnt;
		minKeyLen_ = oldMinKeyLen;
		maxKeyLen_ = oldMaxKeyLen;
		return true;
	}

	inline void _update_key_len(unsigned int len) {
		if (len < minKeyLen_) { minKeyLen_ = len; }
		if (len > maxKeyLen_) { maxKeyLen_ = len; }
	}

	inline void free_node(InNode_t *pn) {
		if (pn->isKey_) {
			KeyNode_t *pk = static_cast<KeyNode_t*>(pn);
			KeyAllocTraits_t::destroy(keyAlloc_, pk);
			KeyAllocTraits_t::deallocate(keyAlloc_, pk, 1);
			--keyCnt_;
		} else {
			InnerAllocTraits_t::destroy(innerAlloc_, pn);
			InnerAllocTraits_t::deallocate(innerAlloc_, pn, 1);
		}
		--nodeCnt_;
	}

	inline void _rewind(InNode_t **ppLast) {
		InNode_t *pn = *ppLast;
		InNode_t *pNxt;
		while (pn) {
			pNxt = pn->pEqNode_;
			free_node(pn);
			pn = pNxt;
		}
	 	*ppLast = nullptr;
	}

	// Free all nodes underneath pn and pn.
	// @todo: do it non-recursively.
	void free_sub_tree(InNode_t *pn) {
		if (!pn) { return; }
		if (pn->pLeftNode_) { free_sub_tree(pn->pLeftNode_); }
		if (pn->pEqNode_) { free_sub_tree(pn->pEqNode_); }
		if (pn->pRightNode_) { free_sub_tree(pn->pRightNode_); }
		free_node(pn);
	}

	template<class Fn_t>
	void traverse_key_pre(InNode_t *pn, Fn_t &fn) {
		if (pn) {
			if (pn->is_key()) { fn(static_cast<KeyNode_t*>(pn)); }
			if (pn->pLeftNode_) { traverse_key_pre(pn->pLeftNode_, fn); }
			if (pn->pEqNode_) { traverse_key_pre(pn->pEqNode_, fn); }
			if (pn->pRightNode_) { traverse_key_pre(pn->pRightNode_, fn); }
		}
	}

	template<class Fn_t>
	void traverse_all_pre(InNode_t *pn, Fn_t &fn) {
		if (pn) {
			fn(pn);
			if (pn->pLeftNode_) { traverse_all_pre(pn->pLeftNode_, fn); }
			if (pn->pEqNode_) { traverse_all_pre(pn->pEqNode_, fn); }
			if (pn->pRightNode_) { traverse_all_pre(pn->pRightNode_, fn); }
		}
	}

	template <typename D, class A>
	friend std::ostream &operator << (
			std::ostream &os, const TernaryTree<D, A> &tst);

};

template <typename Data_t, class Alloc_t>
std::ostream &operator << (std::ostream &os,
		const TernaryTree<Data_t, Alloc_t> &tst)
{
	os << tst.nodeCnt_ << ", " << tst.keyCnt_ << ", " << tst.minKeyLen_ << ", "
			<< tst.maxKeyLen_ << "\n";
	return os;
}

}  // namespace mul

#endif  // MUL_BASE_TERNARY_HPP_
