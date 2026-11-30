// pull.h
//
// Parallel breadth first search, pull direction only, using OpenMP threads on
// a graph's transpose in CSC form (t_row_ptr and t_col_idx).
//
// Each thread scans unvisited vertices in 64-vertex bitmap words so that no two
// threads ever write to the same 64-bit word of the next frontier bitmap,
// eliminating all atomic operations.

#ifndef PULL_H
#define PULL_H

#include <cstdint>
#include <string>
#include <vector>

#include "push_omp.h"

struct PullOmpResult {
  bool ok = false;
  std::string error;
  std::vector<int32_t> level;
  std::vector<int32_t> parent;
};

// Runs parallel pull BFS from source using CSC arrays (t_row_ptr, t_col_idx).
// chunk_vertices is rounded up to a positive multiple of 64 vertices (default
// 64 when chunk_vertices <= 0) so each OpenMP task aligns on 64-bit bitmap
// word boundaries.
PullOmpResult pull_omp(const std::vector<uint32_t>& t_row_ptr,
                       const std::vector<uint32_t>& t_col_idx, uint32_t n,
                       uint32_t source, int threads, PushSchedule schedule,
                       int chunk_vertices);

#endif  // PULL_H
