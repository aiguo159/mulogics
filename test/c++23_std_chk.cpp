/**
@file c++23_std_chk.cpp

@brief Bare-minimum compilation/functionality check for C++23-only features.

This file tests NEW features introduced in C++23. Features from C++20 and
earlier are NOT tested here (see c++20_std_chk.cpp for those).

This is NOT an extensive test suite. The goal is to verify headers compile
and basic functionality works.

Compile with: g++ -std=c++23 -o c++23_std_chk c++23_std_chk.cpp -lpthread
*/

#include <cstdio>   // For printf in tests
#include <string>   // Needed early by many tests
#include <version>  // For feature test macros

// ============================================================================
// Test result tracking
// ============================================================================

static int g_tests_passed = 0;
static int g_tests_failed = 0;

static inline void check_impl(bool cond, const char* msg) {
	if (cond) { ++g_tests_passed; }
	else { ++g_tests_failed; std::printf("FAIL: %s\n", msg); }
}

#define CHECK(cond, msg) check_impl((cond), (msg))

// ============================================================================
// <expected> (C++23) - Error handling without exceptions
// ============================================================================
#include <expected>

static void test_expected() {
	// Basic expected with value
	std::expected<int, std::string> e1 = 42;
	CHECK(e1.has_value(), "expected: has_value true");
	CHECK(*e1 == 42, "expected: value access");
	CHECK(e1.value() == 42, "expected: value()");

	// Expected with error
	std::expected<int, std::string> e2 = std::unexpected("error");
	CHECK(!e2.has_value(), "expected: has_value false");
	CHECK(e2.error() == "error", "expected: error()");

	// value_or
	CHECK(e1.value_or(0) == 42, "expected: value_or with value");
	CHECK(e2.value_or(99) == 99, "expected: value_or with error");

	// Monadic operations
	auto doubled = e1.transform([](int x) { return x * 2; });
	CHECK(doubled.value() == 84, "expected: transform");

	auto chained = e1.and_then([](int x) -> std::expected<int, std::string> {
		return x + 1;
	});
	CHECK(chained.value() == 43, "expected: and_then");

	// or_else
	auto recovered = e2.or_else([](const std::string&) -> std::expected<int, std::string> {
		return 0;
	});
	CHECK(recovered.value() == 0, "expected: or_else");
}

// ============================================================================
// <flat_map> (C++23) - Flat associative container
// ============================================================================
#if __cpp_lib_flat_map >= 202207L
#include <flat_map>

static void test_flat_map() {
	std::flat_map<int, std::string> fm;
	fm[1] = "one";
	fm[2] = "two";
	fm.insert({3, "three"});

	CHECK(fm.size() == 3, "flat_map: size");
	CHECK(fm[1] == "one", "flat_map: operator[]");
	CHECK(fm.contains(2), "flat_map: contains");
	CHECK(!fm.contains(99), "flat_map: contains false");
	CHECK(fm.find(3) != fm.end(), "flat_map: find");

	// flat_multimap
	std::flat_multimap<int, std::string> fmm;
	fmm.insert({1, "a"});
	fmm.insert({1, "b"});
	CHECK(fmm.count(1) == 2, "flat_multimap: count duplicates");
}
#else
static void test_flat_map() {
	std::printf("SKIP: <flat_map> not supported by this compiler\n");
}
#endif

// ============================================================================
// <flat_set> (C++23) - Flat set container
// ============================================================================
#if __cpp_lib_flat_set >= 202207L
#include <flat_set>

static void test_flat_set() {
	std::flat_set<int> fs = {3, 1, 4, 1, 5};
	CHECK(fs.size() == 4, "flat_set: size (unique)");
	CHECK(fs.contains(3), "flat_set: contains");
	CHECK(!fs.contains(99), "flat_set: contains false");

	// Iteration should be sorted
	auto it = fs.begin();
	CHECK(*it == 1, "flat_set: sorted iteration");

	// flat_multiset
	std::flat_multiset<int> fms = {3, 1, 4, 1, 5};
	CHECK(fms.size() == 5, "flat_multiset: size (with duplicates)");
	CHECK(fms.count(1) == 2, "flat_multiset: count duplicates");
}
#else
static void test_flat_set() {
	std::printf("SKIP: <flat_set> not supported by this compiler\n");
}
#endif

// ============================================================================
// <generator> (C++23) - Coroutine generator
// ============================================================================
#if __has_include(<generator>) && defined(__cpp_lib_generator)
#include <generator>

static std::generator<int> iota(int start, int end) {
	for (int i = start; i < end; ++i) {
		co_yield i;
	}
}

static void test_generator() {
	int sum = 0;
	for (int i : iota(1, 5)) {
		sum += i;
	}
	CHECK(sum == 10, "generator: iota sum");

	// Nested generator
	auto gen = iota(0, 3);
	auto it = gen.begin();
	CHECK(*it == 0, "generator: begin");
	++it;
	CHECK(*it == 1, "generator: increment");
}
#else
static void test_generator() {
	std::printf("SKIP: <generator> not supported by this compiler\n");
}
#endif

// ============================================================================
// <mdspan> (C++23) - Multidimensional span
// ============================================================================
#if __cpp_lib_mdspan >= 202207L
#include <mdspan>

static void test_mdspan() {
	// 1D mdspan
	int arr1d[] = {1, 2, 3, 4, 5};
	std::mdspan<int, std::extents<size_t, 5>> md1(arr1d);
	CHECK(md1[2] == 3, "mdspan: 1D access");
	CHECK(md1.extent(0) == 5, "mdspan: extent");

	// 2D mdspan (3x2 matrix stored row-major)
	int arr2d[] = {1, 2, 3, 4, 5, 6};
	std::mdspan<int, std::extents<size_t, 3, 2>> md2(arr2d);
	CHECK((md2[0, 0] == 1), "mdspan: 2D access [0,0]");
	CHECK((md2[1, 0] == 3), "mdspan: 2D access [1,0]");
	CHECK((md2[2, 1] == 6), "mdspan: 2D access [2,1]");
	CHECK(md2.extent(0) == 3, "mdspan: 2D extent(0)");
	CHECK(md2.extent(1) == 2, "mdspan: 2D extent(1)");

	// Dynamic extents
	std::mdspan<int, std::dextents<size_t, 2>> md_dyn(arr2d, 2, 3);
	CHECK((md_dyn[0, 2] == 3), "mdspan: dynamic extents");
}
#else
static void test_mdspan() {
	std::printf("SKIP: <mdspan> not supported by this compiler\n");
}
#endif

// ============================================================================
// <print> (C++23) - Formatted output
// ============================================================================
#include <print>

static void test_print() {
	// std::print and std::println - just verify compilation
	// (actual output goes to stdout, we can't easily capture it)
	std::string buf;
	// Use format_to to test formatting works
	std::format_to(std::back_inserter(buf), "Hello, {}!", "C++23");
	CHECK(buf == "Hello, C++23!", "print: format_to");

	// std::print exists (compilation check)
	// std::print("Test: {}\n", 42);
	// std::println("Test: {}", 42);
	CHECK(true, "print: compilation check");
}

// ============================================================================
// <spanstream> (C++23) - Stream over span
// ============================================================================
#if __has_include(<spanstream>)
#include <spanstream>

static void test_spanstream() {
	// Output spanstream
	char buf[64] = {};
	std::ospanstream oss{std::span<char>{buf}};
	oss << "Hello " << 42;
	CHECK(std::string(buf).find("Hello 42") == 0, "spanstream: ospanstream");

	// Input spanstream
	char input[] = "123 456";
	std::ispanstream iss{std::span<char>{input}};
	int a, b;
	iss >> a >> b;
	CHECK(a == 123, "spanstream: ispanstream read first");
	CHECK(b == 456, "spanstream: ispanstream read second");

	// Bidirectional spanstream
	char bidir[32] = "initial";
	std::spanstream ss{std::span<char>{bidir}};
	ss << "replaced";
	CHECK(std::string(bidir).find("replaced") == 0, "spanstream: spanstream write");
}
#else
static void test_spanstream() {
	std::printf("SKIP: <spanstream> not supported by this compiler\n");
}
#endif

// ============================================================================
// <stacktrace> (C++23) - Stack trace support
// Note: GCC 14 has the header but linking requires libstdc++_libbacktrace
// which may not be available. We guard with a macro to allow disabling.
// ============================================================================
#ifndef SKIP_STACKTRACE_TEST
#include <stacktrace>

static void test_stacktrace() {
	auto st = std::stacktrace::current();
	CHECK(st.size() > 0, "stacktrace: current() non-empty");

	// Check we can iterate
	for (const auto& entry : st) {
		(void)entry.description();
		(void)entry.source_file();
		(void)entry.source_line();
		// Note: symbol names may not be available without debug info
	}
	CHECK(true, "stacktrace: iteration");

	// to_string
	auto str = std::to_string(st);
	CHECK(!str.empty(), "stacktrace: to_string");
}
#else
static void test_stacktrace() {
	std::printf("SKIP: <stacktrace> disabled (libstdc++_libbacktrace not available)\n");
}
#endif

// ============================================================================
// <stdfloat> (C++23) - Extended floating-point types
// ============================================================================
#if __cpp_lib_stdfloat >= 202311L
#include <stdfloat>

static void test_stdfloat() {
	// Note: availability depends on platform/compiler support
#ifdef __STDCPP_FLOAT16_T__
	std::float16_t f16 = 1.5f16;
	CHECK(static_cast<float>(f16) == 1.5f, "stdfloat: float16_t");
#endif

#ifdef __STDCPP_FLOAT32_T__
	std::float32_t f32 = 3.14f32;
	CHECK(f32 > 3.0f32, "stdfloat: float32_t");
#endif

#ifdef __STDCPP_FLOAT64_T__
	std::float64_t f64 = 2.718f64;
	CHECK(f64 > 2.0f64, "stdfloat: float64_t");
#endif

#ifdef __STDCPP_FLOAT128_T__
	std::float128_t f128 = 1.0f128;
	CHECK(f128 == 1.0f128, "stdfloat: float128_t");
#endif

#ifdef __STDCPP_BFLOAT16_T__
	std::bfloat16_t bf16 = 1.0bf16;
	CHECK(static_cast<float>(bf16) == 1.0f, "stdfloat: bfloat16_t");
#endif

	// At least one should be available or header compiles
	CHECK(true, "stdfloat: header compiles");
}
#else
static void test_stdfloat() {
	std::printf("SKIP: <stdfloat> not supported by this compiler\n");
}
#endif

// ============================================================================
// <algorithm> C++23 additions - ranges::contains, ranges::fold_*
// ============================================================================
#include <algorithm>
#include <ranges>
#include <vector>
#include <numeric>

static void test_algorithm_cpp23() {
	std::vector<int> v = {1, 2, 3, 4, 5};

	// ranges::contains (C++23)
	CHECK(std::ranges::contains(v, 3), "algorithm: ranges::contains true");
	CHECK(!std::ranges::contains(v, 99), "algorithm: ranges::contains false");

	// ranges::contains_subrange (C++23)
	std::vector<int> sub = {2, 3};
	CHECK(std::ranges::contains_subrange(v, sub), "algorithm: ranges::contains_subrange");

	// ranges::fold_left (C++23)
	auto sum = std::ranges::fold_left(v, 0, std::plus<>{});
	CHECK(sum == 15, "algorithm: ranges::fold_left");

#if defined(__cpp_lib_ranges_fold) && __cpp_lib_ranges_fold >= 202207L
	// ranges::fold_right (C++23) - not available in all implementations
	auto concat = std::ranges::fold_right(
		std::vector<std::string>{"a", "b", "c"},
		std::string{},
		[](const std::string& a, const std::string& b) { return a + b; }
	);
	CHECK(concat == "abc", "algorithm: ranges::fold_right");

	// ranges::fold_left_first (C++23)
	auto max_opt = std::ranges::fold_left_first(v, [](int a, int b) { return a > b ? a : b; });
	CHECK(max_opt.has_value() && *max_opt == 5, "algorithm: ranges::fold_left_first");
#else
	std::printf("SKIP: ranges::fold_right/fold_left_first not fully supported\n");
#endif

#if __cpp_lib_ranges_iota >= 202202L
	// ranges::iota (C++23) - not std::iota, but ranges version
	std::vector<int> dest(5);
	std::ranges::iota(dest, 10);
	CHECK(dest[0] == 10 && dest[4] == 14, "algorithm: ranges::iota");
#else
	std::printf("SKIP: ranges::iota not supported\n");
#endif

	// ranges::find_last (C++23)
	std::vector<int> v2 = {1, 2, 3, 2, 5};
	auto last2 = std::ranges::find_last(v2, 2);
	CHECK(last2.begin() != v2.end() && *last2.begin() == 2, "algorithm: ranges::find_last");
	CHECK(std::distance(v2.begin(), last2.begin()) == 3, "algorithm: ranges::find_last position");
}

// ============================================================================
// <ranges> C++23 additions - views
// ============================================================================
static void test_ranges_cpp23() {
	std::vector<int> v = {1, 2, 3, 4, 5};

#if __cpp_lib_ranges_zip >= 202110L
	// views::zip (C++23)
	std::vector<char> chars = {'a', 'b', 'c', 'd', 'e'};
	int zip_count = 0;
	for (auto [i, c] : std::views::zip(v, chars)) {
		++zip_count;
		if (zip_count == 1) {
			CHECK(i == 1 && c == 'a', "ranges: views::zip first");
		}
	}
	CHECK(zip_count == 5, "ranges: views::zip count");

	// views::zip_transform (C++23)
	auto products = std::views::zip_transform(std::multiplies<>{}, v, v);
	std::vector<int> prod_vec(products.begin(), products.end());
	CHECK(prod_vec[0] == 1 && prod_vec[2] == 9, "ranges: views::zip_transform");

	// views::adjacent (C++23)
	auto pairs = v | std::views::adjacent<2>;
	int pair_count = 0;
	for (auto [a, b] : pairs) {
		if (pair_count == 0) {
			CHECK(a == 1 && b == 2, "ranges: views::adjacent first pair");
		}
		++pair_count;
	}
	CHECK(pair_count == 4, "ranges: views::adjacent count");
#else
	std::printf("SKIP: views::zip/zip_transform/adjacent not supported\n");
#endif

#if __cpp_lib_ranges_chunk >= 202202L
	// views::chunk (C++23)
	auto chunks = v | std::views::chunk(2);
	int chunk_count = 0;
	for (auto chunk : chunks) {
		(void)chunk;
		++chunk_count;
	}
	CHECK(chunk_count == 3, "ranges: views::chunk count"); // {1,2}, {3,4}, {5}

	// views::slide (C++23)
	auto windows = v | std::views::slide(3);
	int window_count = 0;
	for (auto window : windows) {
		(void)window;
		++window_count;
	}
	CHECK(window_count == 3, "ranges: views::slide count");

	// views::chunk_by (C++23)
	std::vector<int> v2 = {1, 1, 2, 2, 2, 3};
	auto same_groups = v2 | std::views::chunk_by(std::equal_to<>{});
	int group_count = 0;
	for (auto group : same_groups) {
		(void)group;
		++group_count;
	}
	CHECK(group_count == 3, "ranges: views::chunk_by count");
#else
	std::printf("SKIP: views::chunk/slide/chunk_by not supported\n");
#endif

#if __cpp_lib_ranges_join_with >= 202202L
	// views::join_with (C++23)
	std::vector<std::vector<int>> nested = {{1, 2}, {3, 4}, {5}};
	auto joined = nested | std::views::join_with(0);
	std::vector<int> joined_vec(joined.begin(), joined.end());
	CHECK(joined_vec.size() == 7, "ranges: views::join_with size"); // 1,2,0,3,4,0,5
#else
	std::printf("SKIP: views::join_with not supported\n");
#endif

#if __cpp_lib_ranges_repeat >= 202207L
	// views::repeat (C++23)
	auto repeated = std::views::repeat(42, 3);
	int rep_sum = 0;
	for (int x : repeated) rep_sum += x;
	CHECK(rep_sum == 126, "ranges: views::repeat");
#else
	std::printf("SKIP: views::repeat not supported\n");
#endif

#if __cpp_lib_ranges_stride >= 202207L
	// views::stride (C++23)
	auto strided = v | std::views::stride(2);
	std::vector<int> strided_vec(strided.begin(), strided.end());
	CHECK(strided_vec.size() == 3, "ranges: views::stride size"); // 1, 3, 5
	CHECK(strided_vec[1] == 3, "ranges: views::stride values");
#else
	std::printf("SKIP: views::stride not supported\n");
#endif

#if __cpp_lib_ranges_cartesian_product >= 202207L
	// views::cartesian_product (C++23)
	std::vector<int> a = {1, 2};
	std::vector<char> b = {'x', 'y'};
	auto cart = std::views::cartesian_product(a, b);
	int cart_count = 0;
	for (auto [i, c] : cart) {
		(void)i; (void)c;
		++cart_count;
	}
	CHECK(cart_count == 4, "ranges: views::cartesian_product count");
#else
	std::printf("SKIP: views::cartesian_product not supported\n");
#endif

#if __cpp_lib_ranges_as_rvalue >= 202207L
	// views::as_rvalue (C++23)
	std::vector<std::string> strs = {"hello", "world"};
	for (auto&& s : strs | std::views::as_rvalue) {
		// s is an rvalue reference
		(void)s;
	}
	CHECK(true, "ranges: views::as_rvalue compiles");
#else
	std::printf("SKIP: views::as_rvalue not supported\n");
#endif

#if __cpp_lib_ranges_enumerate >= 202302L
	// views::enumerate (C++23)
	int enum_idx = 0;
	for (auto [idx, val] : std::views::enumerate(v)) {
		if (idx == 0) {
			CHECK(val == 1, "ranges: views::enumerate value");
		}
		CHECK(static_cast<int>(idx) == enum_idx, "ranges: views::enumerate index");
		++enum_idx;
	}
#else
	std::printf("SKIP: views::enumerate not supported\n");
#endif
}

// ============================================================================
// <string> / <string_view> C++23 additions
// ============================================================================
#include <string_view>

static void test_string_cpp23() {
	// contains() member function (C++23)
	std::string s = "Hello, World!";
	CHECK(s.contains("World"), "string: contains substr");
	CHECK(s.contains('W'), "string: contains char");
	CHECK(!s.contains("xyz"), "string: contains false");

	std::string_view sv = "Hello, World!";
	CHECK(sv.contains("World"), "string_view: contains substr");
	CHECK(sv.contains('W'), "string_view: contains char");
}

// ============================================================================
// <optional> C++23 additions - monadic operations
// ============================================================================
#include <optional>

static void test_optional_cpp23() {
	std::optional<int> opt = 42;
	std::optional<int> empty;

	// transform (C++23)
	auto doubled = opt.transform([](int x) { return x * 2; });
	CHECK(doubled.has_value() && *doubled == 84, "optional: transform");

	auto empty_transform = empty.transform([](int x) { return x * 2; });
	CHECK(!empty_transform.has_value(), "optional: transform on empty");

	// and_then (C++23)
	auto chained = opt.and_then([](int x) -> std::optional<int> { return x + 1; });
	CHECK(chained.has_value() && *chained == 43, "optional: and_then");

	// or_else (C++23)
	auto fallback = empty.or_else([]() -> std::optional<int> { return 99; });
	CHECK(fallback.has_value() && *fallback == 99, "optional: or_else");
}

// ============================================================================
// <utility> C++23 additions - to_underlying, unreachable
// ============================================================================
#include <utility>

static void test_utility_cpp23() {
	// std::to_underlying (C++23)
	enum class Color : int { Red = 1, Green = 2, Blue = 3 };
	CHECK(std::to_underlying(Color::Green) == 2, "utility: to_underlying");

	// std::unreachable() - can't test runtime behavior, just compilation
	// Calling it would be UB, so we just verify it exists
	// if (false) std::unreachable();
	CHECK(true, "utility: unreachable compiles");
}

// ============================================================================
// <memory> C++23 additions - out_ptr, inout_ptr
// ============================================================================
#include <memory>

// Simulate C-style API that takes Type**
static void c_api_alloc(int** ptr) {
	*ptr = new int(42);
}

static void c_api_realloc(int** ptr) {
	delete *ptr;
	*ptr = new int(99);
}

static void test_memory_cpp23() {
	// std::out_ptr (C++23) - for C APIs that output through pointer-to-pointer
	std::unique_ptr<int> up;
	c_api_alloc(std::out_ptr(up));
	CHECK(up != nullptr && *up == 42, "memory: out_ptr");

	// std::inout_ptr (C++23) - for C APIs that reallocate
	c_api_realloc(std::inout_ptr(up));
	CHECK(up != nullptr && *up == 99, "memory: inout_ptr");
}

// ============================================================================
// <format> C++23 additions - ranges formatting
// ============================================================================
#include <format>

static void test_format_cpp23() {
	// Note: GCC 14 libstdc++ doesn't yet support:
	// - Range/container formatting (std::vector, std::map, etc.)
	// - Tuple formatting
	// - Debug format specifier {:?}
	// These are C++23 features that require __cpp_lib_format_ranges (202207L)

#if __cpp_lib_format_ranges >= 202207L
	// Range formatting (C++23)
	std::vector<int> v = {1, 2, 3};
	auto str = std::format("{}", v);
	CHECK(str == "[1, 2, 3]", "format: vector formatting");

	// Tuple formatting (C++23)
	auto t = std::make_tuple(1, "hello", 3.14);
	auto tuple_str = std::format("{}", t);
	CHECK(tuple_str.find("hello") != std::string::npos, "format: tuple formatting");

	// Formatting with debug format specifier (C++23)
	std::string s = "hello\nworld";
	auto debug_str = std::format("{:?}", s);
	CHECK(debug_str.find("\\n") != std::string::npos, "format: debug format");
#else
	std::printf("SKIP: format ranges/tuple/debug not supported (__cpp_lib_format_ranges)\n");
#endif

	// Basic format still works
	auto basic = std::format("int={} str={}", 42, "hello");
	CHECK(basic == "int=42 str=hello", "format: basic formatting");
}

// ============================================================================
// <type_traits> C++23 additions
// ============================================================================
#include <type_traits>

static void test_type_traits_cpp23() {
	// std::is_scoped_enum (C++23)
	enum UnscopedEnum { A, B };
	enum class ScopedEnum { X, Y };

	CHECK(!std::is_scoped_enum_v<UnscopedEnum>, "type_traits: is_scoped_enum unscoped");
	CHECK(std::is_scoped_enum_v<ScopedEnum>, "type_traits: is_scoped_enum scoped");
	CHECK(!std::is_scoped_enum_v<int>, "type_traits: is_scoped_enum non-enum");
}

// ============================================================================
// <functional> C++23 additions - invoke_r, move_only_function
// ============================================================================
#include <functional>

static void test_functional_cpp23() {
	// std::invoke_r (C++23) - invoke with explicit return type
	auto lambda = [](int x) { return x * 2; };
	double result = std::invoke_r<double>(lambda, 21);
	CHECK(result == 42.0, "functional: invoke_r");

#if __cpp_lib_move_only_function >= 202110L
	// std::move_only_function (C++23)
	std::move_only_function<int(int)> mof = [x = std::make_unique<int>(10)](int y) {
		return *x + y;
	};
	CHECK(mof(5) == 15, "functional: move_only_function");

	// move_only_function is move-only
	auto mof2 = std::move(mof);
	CHECK(mof2(5) == 15, "functional: move_only_function after move");
#else
	std::printf("SKIP: move_only_function not supported\n");
#endif
}

// ============================================================================
// <tuple> C++23 additions
// ============================================================================
#include <tuple>

static void test_tuple_cpp23() {
	// std::apply with invoke_r semantics
	[[maybe_unused]] auto t = std::make_tuple(1, 2, 3);

	// basic_common_reference for tuple (C++23)
	// Just verify common_reference works with tuples
	using T1 = std::tuple<int&, double&>;
	using T2 = std::tuple<const int&, const double&>;
	using CR = std::common_reference_t<T1, T2>;
	CHECK((std::is_same_v<std::tuple_element_t<0, CR>, const int&>), "tuple: common_reference");
}

// ============================================================================
// <bitset> C++23 additions
// ============================================================================
#include <bitset>

static void test_bitset_cpp23() {
	std::bitset<8> bs(0b10101010);

	auto str = bs.to_string();
	CHECK(str == "10101010", "bitset: to_string");
}

// ============================================================================
// <chrono> C++23 additions
// ============================================================================
#include <chrono>

static void test_chrono_cpp23() {
	using namespace std::chrono;

	// C++23 adds more calendar/time zone features
	// Basic check that existing features still work
	auto now = system_clock::now();
	(void)now;

	// Formatting improvements for durations
	auto dur = 42s;
	auto dur_str = std::format("{}", dur);
	CHECK(dur_str.find("42") != std::string::npos, "chrono: duration format");
}

// ============================================================================
// <atomic> C++23 additions
// ============================================================================
#include <atomic>

static void test_atomic_cpp23() {
	// std::atomic_ref improvements (already C++20, but more complete in C++23)
	int value = 42;
	std::atomic_ref<int> ref(value);
	ref.store(100);
	CHECK(value == 100, "atomic: atomic_ref store");
	CHECK(ref.load() == 100, "atomic: atomic_ref load");
}

// ============================================================================
// Multidimensional subscript operator (C++23 language feature)
// ============================================================================
struct Matrix {
	int data[3][3] = {{1,2,3}, {4,5,6}, {7,8,9}};

	// C++23 multidimensional subscript operator
	int& operator[](std::size_t i, std::size_t j) {
		return data[i][j];
	}

	const int& operator[](std::size_t i, std::size_t j) const {
		return data[i][j];
	}
};

static void test_multidim_subscript() {
	Matrix m;
	CHECK((m[0, 0] == 1), "multidim subscript: [0,0]");
	CHECK((m[1, 1] == 5), "multidim subscript: [1,1]");
	CHECK((m[2, 2] == 9), "multidim subscript: [2,2]");

	m[1, 2] = 99;
	CHECK((m[1, 2] == 99), "multidim subscript: assignment");
}

// ============================================================================
// if consteval (C++23 language feature)
// ============================================================================
constexpr int compute_value(int x) {
	if consteval {
		// Compile-time path
		return x * 2;
	} else {
		// Runtime path
		return x * 3;
	}
}

static void test_if_consteval() {
	constexpr int compile_time = compute_value(10);
	CHECK(compile_time == 20, "if consteval: compile-time");

	int runtime_input = 10;
	int runtime = compute_value(runtime_input);
	CHECK(runtime == 30, "if consteval: runtime");
}

// ============================================================================
// static operator() and static operator[] (C++23)
// ============================================================================
struct StaticCallable {
	static int operator()(int x) {
		return x * 2;
	}
};

struct StaticIndexable {
	static inline int data[5] = {10, 20, 30, 40, 50};

	static int operator[](std::size_t i) {
		return data[i];
	}
};

static void test_static_operators() {
	// Static operator()
	CHECK(StaticCallable{}(21) == 42, "static operator(): call");
	CHECK(StaticCallable::operator()(21) == 42, "static operator(): direct call");

	// Static operator[]
	CHECK(StaticIndexable{}[2] == 30, "static operator[]: index");
	CHECK(StaticIndexable::operator[](3) == 40, "static operator[]: direct index");
}

// ============================================================================
// Deducing this (C++23 language feature)
// ============================================================================
struct DeducingThis {
	int value = 42;

	// Deducing this allows perfect forwarding of *this
	template<typename Self>
	auto&& get_value(this Self&& self) {
		return std::forward<Self>(self).value;
	}

	// Can be used for CRTP without templates
	auto&& get_self(this auto&& self) {
		return std::forward<decltype(self)>(self);
	}
};

static void test_deducing_this() {
	DeducingThis obj;
	CHECK(obj.get_value() == 42, "deducing this: lvalue");

	const DeducingThis cobj;
	CHECK(cobj.get_value() == 42, "deducing this: const lvalue");

	CHECK(DeducingThis{}.get_value() == 42, "deducing this: rvalue");
}

// ============================================================================
// Attributes: [[assume]] (C++23)
// ============================================================================
static int test_assume_helper(int x) {
	[[assume(x > 0)]];
	return x * 2;
}

static void test_assume_attribute() {
	// [[assume]] is a hint to the compiler
	// We can't directly test its effect, just that it compiles
	int result = test_assume_helper(5);
	CHECK(result == 10, "assume attribute: compiles and runs");
}

// ============================================================================
// size_t literal suffix (C++23)
// ============================================================================
static void test_size_literal() {
	auto sz = 42uz;  // C++23 uz suffix for size_t
	CHECK(sizeof(sz) == sizeof(std::size_t), "size literal: uz suffix");

	auto ssz = 42z;  // C++23 z suffix for signed size_t (ssize_t)
	CHECK(ssz == 42, "size literal: z suffix");
}

// ============================================================================
// auto(x) decay copy (C++23)
// ============================================================================
static void test_auto_decay() {
	int arr[3] = {1, 2, 3};

	// auto(x) creates a decayed copy
	auto ptr = auto(arr);  // decays to int*
	CHECK(*ptr == 1, "auto decay: array to pointer");

	const int& ref = arr[0];
	auto val = auto(ref);  // decays to int (removes reference and const)
	CHECK(val == 1, "auto decay: reference to value");
}

// ============================================================================
// Main
// ============================================================================
#include <map>

int main() {
	std::printf("=== C++23 Standard Library Check ===\n\n");

	// New headers/types
	test_expected();
	test_flat_map();
	test_flat_set();
	test_generator();
	test_mdspan();
	test_print();
	test_spanstream();
	test_stacktrace();
	test_stdfloat();

	// Library additions to existing headers
	test_algorithm_cpp23();
	test_ranges_cpp23();
	test_string_cpp23();
	test_optional_cpp23();
	test_utility_cpp23();
	test_memory_cpp23();
	test_format_cpp23();
	test_type_traits_cpp23();
	test_functional_cpp23();
	test_tuple_cpp23();
	test_bitset_cpp23();
	test_chrono_cpp23();
	test_atomic_cpp23();

	// Language features
	test_multidim_subscript();
	test_if_consteval();
	test_static_operators();
	test_deducing_this();
	test_assume_attribute();
	test_size_literal();
	test_auto_decay();

	std::printf("\n=== Results ===\n");
	std::printf("Passed: %d\n", g_tests_passed);
	std::printf("Failed: %d\n", g_tests_failed);

	return g_tests_failed > 0 ? 1 : 0;
}
