// timer.cpp
//
// Implementation of the kernel-only timing harness.

#include "timer.h"

#include <algorithm>
#include <chrono>

TimingStats summarize_timings(std::vector<double> samples_ms) {
  TimingStats stats;
  if (samples_ms.empty()) {
    return stats;
  }

  stats.repeats = static_cast<int>(samples_ms.size());
  stats.samples_ms = samples_ms;

  std::sort(samples_ms.begin(), samples_ms.end());
  stats.min_ms = samples_ms.front();
  stats.max_ms = samples_ms.back();

  const size_t n = samples_ms.size();
  if (n % 2 == 1) {
    stats.median_ms = samples_ms[n / 2];
  } else {
    stats.median_ms = 0.5 * (samples_ms[n / 2 - 1] + samples_ms[n / 2]);
  }

  return stats;
}

TimingStats benchmark_kernel(const std::function<void()>& fn, int repeats) {
  if (repeats < 5) {
    repeats = 5;
  }

  std::vector<double> samples;
  samples.reserve(static_cast<size_t>(repeats));

  for (int r = 0; r < repeats; ++r) {
    const auto t0 = std::chrono::steady_clock::now();
    fn();
    const auto t1 = std::chrono::steady_clock::now();
    const double ms =
        std::chrono::duration<double, std::milli>(t1 - t0).count();
    samples.push_back(ms);
  }

  return summarize_timings(std::move(samples));
}
