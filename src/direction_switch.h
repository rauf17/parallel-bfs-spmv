// direction_switch.h
//
// Hybrid direction-optimizing parallel BFS (Beamer et al., 2012) combining
// push (CSR frontier list with atomics) and pull (CSC 64-bit frontier bitmap
// without atomics), switching dynamically based on alpha and beta thresholds.

#ifndef DIRECTION_SWITCH_H
#define DIRECTION_SWITCH_H

#include <cstdint>
#include <string>
#include <vector>

#include "common.h"
#include "push_omp.h"

struct DirectionSwitchResult {
  bool ok = false;
  std::string error;
  std::vector<int32_t> level;
  std::vector<int32_t> parent;
  uint32_t push_levels = 0;
  uint32_t pull_levels = 0;
};

// Runs direction-optimizing BFS from source on graph g (requires both CSR and
// CSC arrays populated in g). Default thresholds are alpha = 14, beta = 24.
DirectionSwitchResult direction_switch_bfs(const Graph& g, uint32_t source,
                                           int threads, PushSchedule schedule,
                                           int chunk, uint64_t alpha = 14,
                                           uint64_t beta = 24);

#endif  // DIRECTION_SWITCH_H
