/*
@file ternary_sanity.cpp

Manual sanity program for TernaryTree packing and printing.
*/

#include "mul/base/ternary.hpp"

#include <array>
#include <iostream>
#include <string_view>

using Tree = mul::TernaryTree<int>;
using PackAlignment = Tree::PackAlignment;

namespace {

constexpr std::array<std::string_view, 37> kKeys{
	"ant",
	"ape",
	"arch",
	"azure",
	"binary",
	"buffer",
	"cacheline",
	"client",
	"codec",
	"compile",
	"counter",
	"debug",
	"delta",
	"engine",
	"forest",
	"gadget",
	"header",
	"index",
	"kernel",
	"lambda",
	"memory",
	"network",
	"object",
	"packet",
	"prefix",
	"query",
	"range",
	"scanner",
	"storage",
	"template",
	"unicode",
	"vector",
	"walker",
	"xray",
	"yellowstone",
	"zebra",
	"allocator-pack-tree-demo-key"
};

static_assert(kKeys.size() == 37);

void fill_tree(Tree &tree)
{
	for (std::size_t i = 0; i < kKeys.size(); ++i) {
		bool isNew = false;
		auto *node = tree.insert(kKeys[i], &isNew, false, static_cast<int>(i));
		if (node == nullptr || !isNew) {
			std::cerr << "failed to insert key[" << i << "] = " << kKeys[i]
					<< "\n";
			std::exit(1);
		}
	}
}

void usage(const char *prog)
{
	std::cout << "Usage: " << prog << " [--all|-a] [--align=default|64|cacheline]\n"
			<< "  --all, -a      print all nodes instead of only key nodes\n"
			<< "  --align VALUE  packed storage alignment: default, 64, cacheline\n";
}

const char *alignment_name(PackAlignment alignment)
{
	switch (alignment) {
	case PackAlignment::default_:
		return "default";
	case PackAlignment::bytes64:
		return "64";
	case PackAlignment::cacheline:
		return "cacheline";
	case PackAlignment::bytes32:
		return "32";
	}
	return "unknown";
}

bool parse_alignment(std::string_view arg, PackAlignment &alignment)
{
	if (arg == "default") {
		alignment = PackAlignment::default_;
	} else if (arg == "64") {
		alignment = PackAlignment::bytes64;
	} else if (arg == "cacheline") {
		alignment = PackAlignment::cacheline;
	} else {
		return false;
	}
	return true;
}

bool parse_args(int argc, const char *argv[], bool &printAll,
		PackAlignment &alignment)
{
	for (int i = 1; i < argc; ++i) {
		std::string_view arg{argv[i]};
		if (arg == "--all" || arg == "-a") {
			printAll = true;
		} else if (arg.starts_with("--align=")) {
			std::string_view value = arg.substr(std::string_view{"--align="}.size());
			if (!parse_alignment(value, alignment)) {
				std::cerr << "unknown alignment: " << value << "\n";
				usage(argv[0]);
				std::exit(2);
			}
		} else if (arg == "--align") {
			if (++i == argc || !parse_alignment(argv[i], alignment)) {
				std::cerr << "missing or invalid alignment after --align\n";
				usage(argv[0]);
				std::exit(2);
			}
		} else if (arg == "--help" || arg == "-h") {
			usage(argv[0]);
			return false;
		} else {
			std::cerr << "unknown argument: " << arg << "\n";
			usage(argv[0]);
			std::exit(2);
		}
	}
	return true;
}

void print_tree(const char *title, Tree &tree, bool printAll)
{
	std::cout << "\n== " << title << " ==\n";
	std::cout << "summary: " << tree;
	std::cout << "root: " << static_cast<void*>(tree.root())
			<< ", packed: " << static_cast<int>(tree.packed()) << "\n";
	if (printAll) {
		tree.print_all_pre(std::cout, true);
	} else {
		tree.print_key_pre(std::cout, true);
	}
}

void verify_tree(Tree &tree)
{
	for (std::size_t i = 0; i < kKeys.size(); ++i) {
		auto *node = tree.find(kKeys[i]);
		if (node == nullptr || node->data_ != static_cast<int>(i)) {
			std::cerr << "failed to find key[" << i << "] = " << kKeys[i]
					<< "\n";
			std::exit(1);
		}
	}
}

}  // namespace

int main(int argc, const char *argv[])
{
	bool printAll = false;
	PackAlignment alignment = PackAlignment::default_;
	if (!parse_args(argc, argv, printAll, alignment)) {
		return 0;
	}
	std::cout << "pack alignment: " << alignment_name(alignment) << "\n";

	Tree tree;
	fill_tree(tree);
	verify_tree(tree);
	print_tree("original", tree, printAll);

	Tree nodesPacked;
	fill_tree(nodesPacked);
	if (!nodesPacked.pack_nodes(alignment)) {
		std::cerr << "pack_nodes() failed\n";
		return 1;
	}
	verify_tree(nodesPacked);
	print_tree("nodes-packed", nodesPacked, printAll);

	//Tree wholeSource;
	//fill_tree(wholeSource);
	Tree *wholePacked = tree.pack_whole(alignment);
	if (wholePacked == nullptr) {
		std::cerr << "pack_whole() failed\n";
		return 1;
	}
	verify_tree(*wholePacked);
	print_tree("whole-packed", *wholePacked, printAll);
	Tree::destroy_packed_whole(wholePacked);

	return 0;
}
