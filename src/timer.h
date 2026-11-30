// timer.h
//
// Kernel-only timing harness for BFS benchmarks. Measures execution time
// strictly around the kernel invocation (excluding graph loading and CSR/CSC
// construction) across multiple repeats and reports minimum, median, and
// maximum times in milliseconds.

#ifndef TIMER_H
#define TIMER_H

#include <chrono>
#include <cstdint>
#include <functional>
#include <vector>

struct TimingStats {
  int repeats = 0;
  double min_ms = 0.0;
  double median_ms = 0.0;
  double max_ms = 0.0;
  std::vector<double> samples_ms;
};

// Computes min, median, and max from a non-empty vector of millisecond samples.
TimingStats summarize_timings(std::vector<double> samples_ms);

// Runs fn() repeats times (enforcing a minimum of 5 repeats) and returns
// kernel-only TimingStats in milliseconds.
TimingStats benchmark_kernel(const std::function<void()>& fn, int repeats = 5);

#endif  // TIMER_H
