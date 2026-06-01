/**
@file perf_harness.hpp

Performance benchmark harness for logging libraries.

Provides common infrastructure for measuring throughput, latency,
and resource usage across different logging implementations.

*/

#ifndef MUL_TEST_PERF_LOGGING_PERF_HARNESS_HPP_
#define MUL_TEST_PERF_LOGGING_PERF_HARNESS_HPP_

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <functional>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>
#include <thread>
#include <vector>

#include <sys/resource.h>
#include <unistd.h>

namespace mul {
namespace perf {

/// Result of a single benchmark run.
struct BenchResult {
	std::string name;
	int num_threads;
	size_t msg_size;
	uint64_t total_messages;
	uint64_t messages_dropped;

	double duration_sec;
	double throughput_msg_per_sec;

	// Latency percentiles in nanoseconds
	double latency_min_ns;
	double latency_p50_ns;
	double latency_p95_ns;
	double latency_p99_ns;
	double latency_max_ns;
	double latency_avg_ns;

	// Resource usage
	double cpu_user_sec;
	double cpu_sys_sec;
	size_t peak_memory_kb;
};

/// Statistics helper for latency calculations.
class LatencyStats {
	std::vector<uint64_t> samples_;

public:
	void reserve(size_t n) { samples_.reserve(n); }

	void add(uint64_t latency_ns) { samples_.push_back(latency_ns); }

	void add_all(const std::vector<uint64_t> &latencies) {
		samples_.insert(samples_.end(), latencies.begin(), latencies.end());
	}

	void compute(BenchResult &result) {
		if (samples_.empty()) {
			result.latency_min_ns = 0;
			result.latency_p50_ns = 0;
			result.latency_p95_ns = 0;
			result.latency_p99_ns = 0;
			result.latency_max_ns = 0;
			result.latency_avg_ns = 0;
			return;
		}

		std::sort(samples_.begin(), samples_.end());

		size_t n = samples_.size();
		result.latency_min_ns = static_cast<double>(samples_.front());
		result.latency_max_ns = static_cast<double>(samples_.back());
		result.latency_p50_ns = static_cast<double>(samples_[n * 50 / 100]);
		result.latency_p95_ns = static_cast<double>(samples_[n * 95 / 100]);
		result.latency_p99_ns = static_cast<double>(samples_[n * 99 / 100]);

		double sum = std::accumulate(samples_.begin(), samples_.end(), 0.0);
		result.latency_avg_ns = sum / static_cast<double>(n);
	}

	size_t count() const { return samples_.size(); }
};

/// Resource usage tracker.
class ResourceTracker {
	struct rusage start_usage_;
	std::chrono::steady_clock::time_point start_time_;

public:
	void start() {
		getrusage(RUSAGE_SELF, &start_usage_);
		start_time_ = std::chrono::steady_clock::now();
	}

	void stop(BenchResult &result) {
		auto end_time = std::chrono::steady_clock::now();
		struct rusage end_usage;
		getrusage(RUSAGE_SELF, &end_usage);

		result.duration_sec = std::chrono::duration<double>(
				end_time - start_time_).count();

		result.cpu_user_sec =
			(end_usage.ru_utime.tv_sec - start_usage_.ru_utime.tv_sec) +
			(end_usage.ru_utime.tv_usec - start_usage_.ru_utime.tv_usec) / 1e6;

		result.cpu_sys_sec =
			(end_usage.ru_stime.tv_sec - start_usage_.ru_stime.tv_sec) +
			(end_usage.ru_stime.tv_usec - start_usage_.ru_stime.tv_usec) / 1e6;

		result.peak_memory_kb = static_cast<size_t>(end_usage.ru_maxrss);
	}
};

/// Generate a log message of specified size.
inline std::string make_message(size_t size, int thread_id, uint64_t seq) {
	std::string msg = "T" + std::to_string(thread_id) +
					  " #" + std::to_string(seq) + " ";
	if (msg.size() < size) {
		msg.append(size - msg.size(), 'X');
	}
	return msg;
}

/// Benchmark configuration.
struct BenchConfig {
	int num_threads = 1;
	uint64_t messages_per_thread = 100000;
	size_t message_size = 100;
	uint64_t warmup_messages = 1000;
	bool measure_latency = true;
};

/// Print benchmark result as a table row.
inline void print_result_header(std::ostream &os) {
	os << std::left
	   << std::setw(25) << "Logger"
	   << std::right
	   << std::setw(8) << "Threads"
	   << std::setw(10) << "MsgSize"
	   << std::setw(15) << "Throughput"
	   << std::setw(12) << "p50(ns)"
	   << std::setw(12) << "p95(ns)"
	   << std::setw(12) << "p99(ns)"
	   << std::setw(12) << "max(ns)"
	   << std::setw(10) << "Drops"
	   << "\n";
	os << std::string(116, '-') << "\n";
}

inline void print_result(std::ostream &os, const BenchResult &r) {
	os << std::left
	   << std::setw(25) << r.name
	   << std::right
	   << std::setw(8) << r.num_threads
	   << std::setw(10) << r.msg_size
	   << std::setw(15) << std::fixed << std::setprecision(0)
	   << r.throughput_msg_per_sec
	   << std::setw(12) << std::setprecision(0) << r.latency_p50_ns
	   << std::setw(12) << r.latency_p95_ns
	   << std::setw(12) << r.latency_p99_ns
	   << std::setw(12) << r.latency_max_ns
	   << std::setw(10) << r.messages_dropped
	   << "\n";
}

inline void print_result_csv_header(std::ostream &os) {
	os << "name,threads,msg_size,total_msgs,throughput,duration_sec,"
	   << "lat_min_ns,lat_p50_ns,lat_p95_ns,lat_p99_ns,lat_max_ns,lat_avg_ns,"
	   << "drops,cpu_user_sec,cpu_sys_sec,peak_mem_kb\n";
}

inline void print_result_csv(std::ostream &os, const BenchResult &r) {
	os << r.name << ","
	   << r.num_threads << ","
	   << r.msg_size << ","
	   << r.total_messages << ","
	   << std::fixed << std::setprecision(2) << r.throughput_msg_per_sec << ","
	   << r.duration_sec << ","
	   << std::setprecision(0)
	   << r.latency_min_ns << ","
	   << r.latency_p50_ns << ","
	   << r.latency_p95_ns << ","
	   << r.latency_p99_ns << ","
	   << r.latency_max_ns << ","
	   << r.latency_avg_ns << ","
	   << r.messages_dropped << ","
	   << std::setprecision(4)
	   << r.cpu_user_sec << ","
	   << r.cpu_sys_sec << ","
	   << r.peak_memory_kb << "\n";
}

}  // namespace perf
}  // namespace mul

#endif  // MUL_TEST_PERF_LOGGING_PERF_HARNESS_HPP_
