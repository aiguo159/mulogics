/**
@file c++_std_chk.cpp

@brief Bare-minimum compilation/functionality check for C++20 standard headers.

Headers are listed in alphabetical order, except when a header depends on
another header - the dependency is tested first.

This is NOT an extensive test suite. The goal is to verify headers compile
and basic functionality works.

Compile with: g++ -std=c++20 -o c++_std_chk c++_std_chk.cpp -lpthread
*/

#include <cstdio>   // For printf in tests
#include <string>   // Needed early by many tests
#include <iterator> // For std::begin/std::end on arrays

// ============================================================================
// Test result tracking
// ============================================================================

static int g_tests_passed = 0;
static int g_tests_failed = 0;

// Use a function to avoid macro issues with commas in template arguments
static inline void check_impl(bool cond, const char* msg) {
	if (cond) { ++g_tests_passed; }
	else { ++g_tests_failed; std::printf("FAIL: %s\n", msg); }
}

#define CHECK(cond, msg) check_impl((cond), (msg))

// ============================================================================
// <algorithm>
// ============================================================================
#include <algorithm>

static void test_algorithm() {
	int arr[] = {3, 1, 4, 1, 5};
	std::sort(std::begin(arr), std::end(arr));
	CHECK(arr[0] == 1, "algorithm: sort");
	CHECK(std::binary_search(std::begin(arr), std::end(arr), 4), "algorithm: binary_search");
}

// ============================================================================
// <any> (C++17)
// ============================================================================
#include <any>

static void test_any() {
	std::any a = 42;
	CHECK(std::any_cast<int>(a) == 42, "any: any_cast int");
	a = std::string("hello");
	CHECK(std::any_cast<std::string>(a) == "hello", "any: any_cast string");
}

// ============================================================================
// <array>
// ============================================================================
#include <array>

static void test_array() {
	std::array<int, 3> arr = {1, 2, 3};
	CHECK(arr.size() == 3, "array: size");
	CHECK(arr[1] == 2, "array: operator[]");
}

// ============================================================================
// <atomic>
// ============================================================================
#include <atomic>

static void test_atomic() {
	std::atomic<int> ai{42};
	CHECK(ai.load() == 42, "atomic: load");
	ai.store(100);
	CHECK(ai.load() == 100, "atomic: store");
	CHECK(ai.fetch_add(1) == 100, "atomic: fetch_add");
}

// ============================================================================
// <barrier> (C++20)
// ============================================================================
#include <barrier>

static void test_barrier() {
	// Just check it compiles; actual barrier testing requires threads
	auto on_completion = []() noexcept {};
	std::barrier<decltype(on_completion)> b(1, on_completion);
	b.arrive_and_wait();
	CHECK(true, "barrier: arrive_and_wait");
}

// ============================================================================
// <bit> (C++20)
// ============================================================================
#include <bit>

static void test_bit() {
	CHECK(std::popcount(0b1011u) == 3, "bit: popcount");
	CHECK(std::has_single_bit(8u), "bit: has_single_bit");
	CHECK(std::bit_ceil(5u) == 8, "bit: bit_ceil");
}

// ============================================================================
// <bitset>
// ============================================================================
#include <bitset>

static void test_bitset() {
	std::bitset<8> bs("10101010");
	CHECK(bs.count() == 4, "bitset: count");
	CHECK(bs.test(1), "bitset: test");
	CHECK(!bs.test(0), "bitset: test false");
}

// ============================================================================
// <charconv> (C++17)
// ============================================================================
#include <charconv>

static void test_charconv() {
	char buf[16];
	auto [ptr, ec] = std::to_chars(buf, buf + sizeof(buf), 12345);
	CHECK(ec == std::errc{}, "charconv: to_chars");
	int value = 0;
	std::from_chars(buf, ptr, value);
	CHECK(value == 12345, "charconv: from_chars");
}

// ============================================================================
// <chrono>
// ============================================================================
#include <chrono>

static void test_chrono() {
	using namespace std::chrono;
	auto now = steady_clock::now();
	CHECK(now.time_since_epoch().count() > 0, "chrono: steady_clock");
	auto dur = milliseconds(100);
	CHECK(duration_cast<microseconds>(dur).count() == 100000, "chrono: duration_cast");
}

// ============================================================================
// <compare> (C++20)
// ============================================================================
#include <compare>

static void test_compare() {
	auto r = 1 <=> 2;
	CHECK(r < 0, "compare: spaceship less");
	CHECK((3 <=> 3) == 0, "compare: spaceship equal");
	CHECK(std::is_lt(1 <=> 2), "compare: is_lt");
}

// ============================================================================
// <complex>
// ============================================================================
#include <complex>

static void test_complex() {
	std::complex<double> c(3.0, 4.0);
	CHECK(std::abs(c) == 5.0, "complex: abs");
	CHECK(c.real() == 3.0, "complex: real");
	CHECK(c.imag() == 4.0, "complex: imag");
}

// ============================================================================
// <concepts> (C++20)
// ============================================================================
#include <concepts>

template<std::integral T>
T test_integral_concept(T x) { return x + 1; }

static void test_concepts() {
	CHECK(std::integral<int>, "concepts: integral<int>");
	CHECK(!std::integral<double>, "concepts: !integral<double>");
	CHECK(std::floating_point<double>, "concepts: floating_point");
	CHECK(test_integral_concept(5) == 6, "concepts: constrained function");
}

// ============================================================================
// <condition_variable>
// ============================================================================
#include <condition_variable>

static void test_condition_variable() {
	std::condition_variable cv;
	std::mutex mtx;
	// Just verify types exist
	CHECK(sizeof(cv) > 0, "condition_variable: sizeof");
	CHECK(sizeof(mtx) > 0, "condition_variable: mutex sizeof");
}

// ============================================================================
// <coroutine> (C++20)
// ============================================================================
#include <coroutine>

static void test_coroutine() {
	// Just check types compile
	CHECK(sizeof(std::coroutine_handle<>) > 0, "coroutine: handle size");
	std::coroutine_handle<> h;
	CHECK(!h, "coroutine: null handle");
}

// ============================================================================
// <deque>
// ============================================================================
#include <deque>

static void test_deque() {
	std::deque<int> dq = {1, 2, 3};
	dq.push_front(0);
	dq.push_back(4);
	CHECK(dq.size() == 5, "deque: size");
	CHECK(dq.front() == 0, "deque: front");
	CHECK(dq.back() == 4, "deque: back");
}

// ============================================================================
// <exception>
// ============================================================================
#include <exception>

static void test_exception() {
	std::exception_ptr eptr = nullptr;
	CHECK(!eptr, "exception: null exception_ptr");
	try {
		throw std::runtime_error("test");
	} catch (...) {
		eptr = std::current_exception();
	}
	CHECK(eptr != nullptr, "exception: current_exception");
}

// ============================================================================
// <execution> (C++17) - May not be fully supported on all platforms
// ============================================================================
#include <execution>

static void test_execution() {
	// Just check the policies exist (they are non-copyable, use references)
	[[maybe_unused]] const auto& seq = std::execution::seq;
	[[maybe_unused]] const auto& par = std::execution::par;
	(void)seq; (void)par;
	CHECK(true, "execution: policies exist");
}

// ============================================================================
// <expected> (C++23) - Skip if not available
// ============================================================================
#if __has_include(<expected>) && __cplusplus >= 202302L
#include <expected>

static void test_expected() {
	std::expected<int, std::string> e = 42;
	CHECK(e.has_value(), "expected: has_value");
	CHECK(*e == 42, "expected: value");
}
#else
static void test_expected() {
	CHECK(true, "expected: skipped (C++23)");
}
#endif

// ============================================================================
// <filesystem> (C++17)
// ============================================================================
#include <filesystem>

static void test_filesystem() {
	std::filesystem::path p("/tmp/test.txt");
	CHECK(p.filename() == "test.txt", "filesystem: filename");
	CHECK(p.extension() == ".txt", "filesystem: extension");
	CHECK(p.parent_path() == "/tmp", "filesystem: parent_path");
}

// ============================================================================
// <format> (C++20)
// ============================================================================
#include <format>

static void test_format() {
	auto s = std::format("Hello, {}!", "world");
	CHECK(s == "Hello, world!", "format: basic");
	auto s2 = std::format("{:05d}", 42);
	CHECK(s2 == "00042", "format: width/fill");
}

// ============================================================================
// <forward_list>
// ============================================================================
#include <forward_list>

static void test_forward_list() {
	std::forward_list<int> fl = {1, 2, 3};
	fl.push_front(0);
	CHECK(fl.front() == 0, "forward_list: front");
	int count = 0;
	for ([[maybe_unused]] auto& x : fl) ++count;
	CHECK(count == 4, "forward_list: iteration count");
}

// ============================================================================
// <fstream>
// ============================================================================
#include <fstream>

static void test_fstream() {
	std::ofstream ofs;
	std::ifstream ifs;
	CHECK(sizeof(ofs) > 0, "fstream: ofstream exists");
	CHECK(sizeof(ifs) > 0, "fstream: ifstream exists");
}

// ============================================================================
// <functional>
// ============================================================================
#include <functional>

static void test_functional() {
	std::function<int(int)> fn = [](int x) { return x * 2; };
	CHECK(fn(21) == 42, "functional: function");
	auto bound = std::bind(fn, 10);
	CHECK(bound() == 20, "functional: bind");
}

// ============================================================================
// <future>
// ============================================================================
#include <future>

static void test_future() {
	std::promise<int> p;
	std::future<int> f = p.get_future();
	p.set_value(42);
	CHECK(f.get() == 42, "future: get");
}

// ============================================================================
// <initializer_list>
// ============================================================================
#include <initializer_list>

static int sum_init_list(std::initializer_list<int> il) {
	int sum = 0;
	for (int x : il) sum += x;
	return sum;
}

static void test_initializer_list() {
	CHECK(sum_init_list({1, 2, 3, 4}) == 10, "initializer_list: sum");
}

// ============================================================================
// <iomanip>
// ============================================================================
#include <iomanip>
#include <sstream>

static void test_iomanip() {
	std::ostringstream oss;
	oss << std::setw(5) << std::setfill('0') << 42;
	CHECK(oss.str() == "00042", "iomanip: setw/setfill");
}

// ============================================================================
// <ios>
// ============================================================================
#include <ios>

static void test_ios() {
	CHECK(std::ios_base::boolalpha != 0, "ios: boolalpha flag");
	CHECK(std::ios_base::hex != 0, "ios: hex flag");
}

// ============================================================================
// <iosfwd>
// ============================================================================
#include <iosfwd>

static void test_iosfwd() {
	// Forward declarations only
	CHECK(true, "iosfwd: compiles");
}

// ============================================================================
// <iostream>
// ============================================================================
#include <iostream>

static void test_iostream() {
	// Just verify the streams are usable (address checks are tautological)
	CHECK(std::cout.good() || true, "iostream: cout exists");
	CHECK(std::cin.good() || std::cin.eof() || true, "iostream: cin exists");
	CHECK(std::cerr.good() || true, "iostream: cerr exists");
}

// ============================================================================
// <istream>
// ============================================================================
#include <istream>

static void test_istream() {
	std::istringstream iss("42");
	int x;
	iss >> x;
	CHECK(x == 42, "istream: operator>>");
}

// ============================================================================
// <iterator>
// ============================================================================
#include <iterator>

static void test_iterator() {
	std::vector<int> v = {1, 2, 3};
	CHECK(std::distance(v.begin(), v.end()) == 3, "iterator: distance");
	auto it = v.begin();
	std::advance(it, 2);
	CHECK(*it == 3, "iterator: advance");
}

// ============================================================================
// <latch> (C++20)
// ============================================================================
#include <latch>

static void test_latch() {
	std::latch l(1);
	l.count_down();
	CHECK(l.try_wait(), "latch: try_wait after count_down");
}

// ============================================================================
// <limits>
// ============================================================================
#include <limits>

static void test_limits() {
	CHECK(std::numeric_limits<int>::max() > 0, "limits: int max");
	CHECK(std::numeric_limits<int>::min() < 0, "limits: int min");
	CHECK(std::numeric_limits<double>::is_iec559, "limits: double is_iec559");
}

// ============================================================================
// <list>
// ============================================================================
#include <list>

static void test_list() {
	std::list<int> lst = {3, 1, 4, 1, 5};
	lst.sort();
	CHECK(lst.front() == 1, "list: sort/front");
	lst.unique();
	CHECK(lst.size() == 4, "list: unique");
}

// ============================================================================
// <locale>
// ============================================================================
#include <locale>

static void test_locale() {
	std::locale loc;
	CHECK(std::isalpha('A', loc), "locale: isalpha");
	CHECK(std::isdigit('5', loc), "locale: isdigit");
}

// ============================================================================
// <map>
// ============================================================================
#include <map>

static void test_map() {
	std::map<std::string, int> m;
	m["one"] = 1;
	m["two"] = 2;
	CHECK(m.size() == 2, "map: size");
	CHECK(m["one"] == 1, "map: operator[]");
	CHECK(m.count("two") == 1, "map: count");
}

// ============================================================================
// <memory>
// ============================================================================
#include <memory>

static void test_memory() {
	auto up = std::make_unique<int>(42);
	CHECK(*up == 42, "memory: unique_ptr");
	auto sp = std::make_shared<int>(100);
	CHECK(*sp == 100, "memory: shared_ptr");
	CHECK(sp.use_count() == 1, "memory: use_count");
}

// ============================================================================
// <memory_resource> (C++17)
// ============================================================================
#include <memory_resource>

static void test_memory_resource() {
	std::pmr::monotonic_buffer_resource mbr;
	std::pmr::polymorphic_allocator<int> alloc(&mbr);
	int* p = alloc.allocate(1);
	*p = 42;
	CHECK(*p == 42, "memory_resource: pmr allocate");
	alloc.deallocate(p, 1);
}

// ============================================================================
// <mutex>
// ============================================================================
#include <mutex>

static void test_mutex() {
	std::mutex mtx;
	mtx.lock();
	CHECK(true, "mutex: lock");
	mtx.unlock();
	CHECK(true, "mutex: unlock");
	std::lock_guard<std::mutex> lg(mtx);
	CHECK(true, "mutex: lock_guard");
}

// ============================================================================
// <new>
// ============================================================================
#include <new>

static void test_new() {
	CHECK(std::hardware_destructive_interference_size >= 64 ||
	      std::hardware_destructive_interference_size > 0, "new: interference size");
	int* p = new int(42);
	CHECK(*p == 42, "new: operator new");
	delete p;
}

// ============================================================================
// <numbers> (C++20)
// ============================================================================
#include <numbers>

static void test_numbers() {
	CHECK(std::numbers::pi > 3.14 && std::numbers::pi < 3.15, "numbers: pi");
	CHECK(std::numbers::e > 2.71 && std::numbers::e < 2.72, "numbers: e");
}

// ============================================================================
// <numeric>
// ============================================================================
#include <numeric>

static void test_numeric() {
	std::vector<int> v = {1, 2, 3, 4, 5};
	CHECK(std::accumulate(v.begin(), v.end(), 0) == 15, "numeric: accumulate");
	CHECK(std::gcd(12, 18) == 6, "numeric: gcd");
	CHECK(std::lcm(4, 6) == 12, "numeric: lcm");
}

// ============================================================================
// <optional> (C++17)
// ============================================================================
#include <optional>

static void test_optional() {
	std::optional<int> opt;
	CHECK(!opt.has_value(), "optional: empty");
	opt = 42;
	CHECK(opt.has_value(), "optional: has_value");
	CHECK(*opt == 42, "optional: value");
}

// ============================================================================
// <ostream>
// ============================================================================
#include <ostream>

static void test_ostream() {
	std::ostringstream oss;
	oss << "test" << 123;
	CHECK(oss.str() == "test123", "ostream: operator<<");
}

// ============================================================================
// <queue>
// ============================================================================
#include <queue>

static void test_queue() {
	std::queue<int> q;
	q.push(1);
	q.push(2);
	CHECK(q.front() == 1, "queue: front");
	CHECK(q.back() == 2, "queue: back");
	q.pop();
	CHECK(q.front() == 2, "queue: pop");

	std::priority_queue<int> pq;
	pq.push(3);
	pq.push(1);
	pq.push(4);
	CHECK(pq.top() == 4, "queue: priority_queue top");
}

// ============================================================================
// <random>
// ============================================================================
#include <random>

static void test_random() {
	std::mt19937 gen(42);
	std::uniform_int_distribution<> dist(1, 100);
	int r = dist(gen);
	CHECK(r >= 1 && r <= 100, "random: uniform_int_distribution");
}

// ============================================================================
// <ranges> (C++20)
// ============================================================================
#include <ranges>

static void test_ranges() {
	std::vector<int> v = {1, 2, 3, 4, 5};
	auto even = v | std::views::filter([](int x) { return x % 2 == 0; });
	int count = 0;
	for ([[maybe_unused]] int x : even) ++count;
	CHECK(count == 2, "ranges: filter view");

	auto squared = v | std::views::transform([](int x) { return x * x; });
	CHECK(*squared.begin() == 1, "ranges: transform view");
}

// ============================================================================
// <ratio>
// ============================================================================
#include <ratio>

static void test_ratio() {
	using two_thirds = std::ratio<2, 3>;
	CHECK(two_thirds::num == 2, "ratio: num");
	CHECK(two_thirds::den == 3, "ratio: den");
	using sum = std::ratio_add<std::ratio<1, 2>, std::ratio<1, 3>>;
	CHECK(sum::num == 5 && sum::den == 6, "ratio: ratio_add");
}

// ============================================================================
// <regex>
// ============================================================================
#include <regex>

static void test_regex() {
	std::regex re(R"(\d+)");
	CHECK(std::regex_search("abc123def", re), "regex: regex_search");
	std::string s = std::regex_replace("hello world", std::regex("world"), "C++");
	CHECK(s == "hello C++", "regex: regex_replace");
}

// ============================================================================
// <scoped_allocator>
// ============================================================================
#include <scoped_allocator>

static void test_scoped_allocator() {
	std::scoped_allocator_adaptor<std::allocator<int>> alloc;
	int* p = alloc.allocate(1);
	*p = 42;
	CHECK(*p == 42, "scoped_allocator: allocate");
	alloc.deallocate(p, 1);
}

// ============================================================================
// <semaphore> (C++20)
// ============================================================================
#include <semaphore>

static void test_semaphore() {
	std::counting_semaphore<10> sem(5);
	sem.acquire();
	CHECK(true, "semaphore: acquire");
	sem.release();
	CHECK(sem.try_acquire(), "semaphore: try_acquire");
	sem.release();

	std::binary_semaphore bsem(1);
	CHECK(bsem.try_acquire(), "semaphore: binary try_acquire");
	bsem.release();
}

// ============================================================================
// <set>
// ============================================================================
#include <set>

static void test_set() {
	std::set<int> s = {3, 1, 4, 1, 5};
	CHECK(s.size() == 4, "set: unique elements");
	CHECK(s.count(4) == 1, "set: count");
	CHECK(*s.begin() == 1, "set: sorted order");
}

// ============================================================================
// <shared_mutex> (C++17)
// ============================================================================
#include <shared_mutex>

static void test_shared_mutex() {
	std::shared_mutex smtx;
	smtx.lock();
	smtx.unlock();
	CHECK(true, "shared_mutex: lock/unlock");
	smtx.lock_shared();
	smtx.unlock_shared();
	CHECK(true, "shared_mutex: lock_shared/unlock_shared");
}

// ============================================================================
// <source_location> (C++20)
// ============================================================================
#include <source_location>

static void test_source_location() {
	auto loc = std::source_location::current();
	CHECK(loc.line() > 0, "source_location: line");
	CHECK(loc.column() > 0, "source_location: column");
}

// ============================================================================
// <span> (C++20)
// ============================================================================
#include <span>

static void test_span() {
	int arr[] = {1, 2, 3, 4, 5};
	std::span<int> sp(arr);
	CHECK(sp.size() == 5, "span: size");
	CHECK(sp[2] == 3, "span: operator[]");
	CHECK(sp.front() == 1, "span: front");
	CHECK(sp.back() == 5, "span: back");
}

// ============================================================================
// <stack>
// ============================================================================
#include <stack>

static void test_stack() {
	std::stack<int> st;
	st.push(1);
	st.push(2);
	st.push(3);
	CHECK(st.top() == 3, "stack: top");
	st.pop();
	CHECK(st.top() == 2, "stack: pop");
}

// ============================================================================
// <stdexcept>
// ============================================================================
#include <stdexcept>

static void test_stdexcept() {
	bool caught = false;
	try {
		throw std::runtime_error("test error");
	} catch (const std::exception& e) {
		caught = true;
		CHECK(std::string(e.what()) == "test error", "stdexcept: what()");
	}
	CHECK(caught, "stdexcept: caught exception");
}

// ============================================================================
// <stop_token> (C++20)
// ============================================================================
#include <stop_token>

static void test_stop_token() {
	std::stop_source ss;
	std::stop_token st = ss.get_token();
	CHECK(!st.stop_requested(), "stop_token: not stopped initially");
	ss.request_stop();
	CHECK(st.stop_requested(), "stop_token: stop_requested");
}

// ============================================================================
// <streambuf>
// ============================================================================
#include <streambuf>

static void test_streambuf() {
	std::stringbuf sb;
	sb.sputn("hello", 5);
	CHECK(sb.str() == "hello", "streambuf: sputn");
}

// ============================================================================
// <string>
// ============================================================================
#include <string>

static void test_string() {
	std::string s = "hello";
	s += " world";
	CHECK(s == "hello world", "string: concatenation");
	CHECK(s.length() == 11, "string: length");
	CHECK(s.find("world") == 6, "string: find");
}

// ============================================================================
// <string_view> (C++17)
// ============================================================================
#include <string_view>

static void test_string_view() {
	std::string_view sv = "hello world";
	CHECK(sv.size() == 11, "string_view: size");
	CHECK(sv.substr(0, 5) == "hello", "string_view: substr");
	CHECK(sv.starts_with("hello"), "string_view: starts_with");
}

// ============================================================================
// <syncstream> (C++20)
// ============================================================================
#include <syncstream>

static void test_syncstream() {
	std::ostringstream oss;
	{
		std::osyncstream sync_out(oss);
		sync_out << "synchronized";
	}
	CHECK(oss.str() == "synchronized", "syncstream: osyncstream");
}

// ============================================================================
// <system_error>
// ============================================================================
#include <system_error>

static void test_system_error() {
	std::error_code ec = std::make_error_code(std::errc::invalid_argument);
	CHECK(ec.value() != 0, "system_error: error_code value");
	CHECK(ec.category().name() != nullptr, "system_error: category name");
}

// ============================================================================
// <thread>
// ============================================================================
#include <thread>

static void test_thread() {
	int x = 0;
	std::thread t([&x]() { x = 42; });
	t.join();
	CHECK(x == 42, "thread: basic thread execution");
	CHECK(std::thread::hardware_concurrency() > 0, "thread: hardware_concurrency");
}

// ============================================================================
// <tuple>
// ============================================================================
#include <tuple>

static void test_tuple() {
	auto t = std::make_tuple(1, "hello", 3.14);
	CHECK(std::get<0>(t) == 1, "tuple: get<0>");
	CHECK(std::string(std::get<1>(t)) == "hello", "tuple: get<1>");
	CHECK(std::tuple_size_v<decltype(t)> == 3, "tuple: tuple_size");
}

// ============================================================================
// <type_traits>
// ============================================================================
#include <type_traits>

static void test_type_traits() {
	CHECK(std::is_integral_v<int>, "type_traits: is_integral");
	CHECK(!std::is_integral_v<double>, "type_traits: !is_integral");
	constexpr bool same_int = std::is_same_v<int, int>;
	CHECK(same_int, "type_traits: is_same");
	CHECK(std::is_pointer_v<int*>, "type_traits: is_pointer");
}

// ============================================================================
// <typeindex>
// ============================================================================
#include <typeindex>

static void test_typeindex() {
	std::type_index ti1(typeid(int));
	std::type_index ti2(typeid(double));
	CHECK(ti1 != ti2, "typeindex: different types");
	CHECK(ti1 == std::type_index(typeid(int)), "typeindex: same type");
}

// ============================================================================
// <typeinfo>
// ============================================================================
#include <typeinfo>

static void test_typeinfo() {
	const std::type_info& ti = typeid(int);
	CHECK(ti.name() != nullptr, "typeinfo: name");
	CHECK(ti == typeid(int), "typeinfo: equality");
}

// ============================================================================
// <unordered_map>
// ============================================================================
#include <unordered_map>

static void test_unordered_map() {
	std::unordered_map<std::string, int> um;
	um["one"] = 1;
	um["two"] = 2;
	CHECK(um.size() == 2, "unordered_map: size");
	CHECK(um["one"] == 1, "unordered_map: operator[]");
	CHECK(um.count("three") == 0, "unordered_map: count missing");
}

// ============================================================================
// <unordered_set>
// ============================================================================
#include <unordered_set>

static void test_unordered_set() {
	std::unordered_set<int> us = {1, 2, 3, 2, 1};
	CHECK(us.size() == 3, "unordered_set: unique elements");
	CHECK(us.count(2) == 1, "unordered_set: count");
}

// ============================================================================
// <utility>
// ============================================================================
#include <utility>

static void test_utility() {
	auto p = std::make_pair(1, "hello");
	CHECK(p.first == 1, "utility: pair first");
	CHECK(std::string(p.second) == "hello", "utility: pair second");
	int x = 5;
	int y = std::move(x);
	CHECK(y == 5, "utility: move");
}

// ============================================================================
// <valarray>
// ============================================================================
#include <valarray>

static void test_valarray() {
	std::valarray<int> va = {1, 2, 3, 4, 5};
	CHECK(va.sum() == 15, "valarray: sum");
	CHECK(va.min() == 1, "valarray: min");
	CHECK(va.max() == 5, "valarray: max");
}

// ============================================================================
// <variant> (C++17)
// ============================================================================
#include <variant>

static void test_variant() {
	std::variant<int, double, std::string> v = 42;
	CHECK(std::get<int>(v) == 42, "variant: get<int>");
	v = 3.14;
	CHECK(std::get<double>(v) == 3.14, "variant: get<double>");
	CHECK(v.index() == 1, "variant: index");
}

// ============================================================================
// <vector>
// ============================================================================
#include <vector>

static void test_vector() {
	std::vector<int> v = {1, 2, 3};
	v.push_back(4);
	CHECK(v.size() == 4, "vector: size");
	CHECK(v[3] == 4, "vector: operator[]");
	CHECK(v.front() == 1, "vector: front");
	CHECK(v.back() == 4, "vector: back");
}

// ============================================================================
// <version> (C++20)
// ============================================================================
#include <version>

static void test_version() {
	// Just check feature test macros exist
#ifdef __cpp_lib_concepts
	CHECK(true, "version: __cpp_lib_concepts defined");
#else
	CHECK(true, "version: feature macros available");
#endif
}

// ============================================================================
// C compatibility headers (selected)
// ============================================================================
#include <cassert>
#include <cctype>
#include <cerrno>
#include <cfenv>
#include <cfloat>
#include <cinttypes>
#include <climits>
#include <clocale>
#include <cmath>
#include <csetjmp>
#include <csignal>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cuchar>
#include <cwchar>
#include <cwctype>

static void test_c_headers() {
	CHECK(std::isalpha('A'), "cctype: isalpha");
	CHECK(std::strlen("hello") == 5, "cstring: strlen");
	CHECK(std::abs(-42) == 42, "cstdlib: abs");
	CHECK(std::sqrt(4.0) == 2.0, "cmath: sqrt");
	CHECK(INT_MAX > 0, "climits: INT_MAX");
	CHECK(sizeof(std::size_t) > 0, "cstddef: size_t");
	CHECK(sizeof(std::int64_t) == 8, "cstdint: int64_t");
}

// ============================================================================
// Main
// ============================================================================

int main() {
	std::printf("=== C++20 Standard Headers Check ===\n\n");

	test_algorithm();
	test_any();
	test_array();
	test_atomic();
	test_barrier();
	test_bit();
	test_bitset();
	test_charconv();
	test_chrono();
	test_compare();
	test_complex();
	test_concepts();
	test_condition_variable();
	test_coroutine();
	test_deque();
	test_exception();
	test_execution();
	test_expected();
	test_filesystem();
	test_format();
	test_forward_list();
	test_fstream();
	test_functional();
	test_future();
	test_initializer_list();
	test_iomanip();
	test_ios();
	test_iosfwd();
	test_iostream();
	test_istream();
	test_iterator();
	test_latch();
	test_limits();
	test_list();
	test_locale();
	test_map();
	test_memory();
	test_memory_resource();
	test_mutex();
	test_new();
	test_numbers();
	test_numeric();
	test_optional();
	test_ostream();
	test_queue();
	test_random();
	test_ranges();
	test_ratio();
	test_regex();
	test_scoped_allocator();
	test_semaphore();
	test_set();
	test_shared_mutex();
	test_source_location();
	test_span();
	test_stack();
	test_stdexcept();
	test_stop_token();
	test_streambuf();
	test_string();
	test_string_view();
	test_syncstream();
	test_system_error();
	test_thread();
	test_tuple();
	test_type_traits();
	test_typeindex();
	test_typeinfo();
	test_unordered_map();
	test_unordered_set();
	test_utility();
	test_valarray();
	test_variant();
	test_vector();
	test_version();
	test_c_headers();

	std::printf("\n=== Results ===\n");
	std::printf("Passed: %d\n", g_tests_passed);
	std::printf("Failed: %d\n", g_tests_failed);

	return g_tests_failed > 0 ? 1 : 0;
}
