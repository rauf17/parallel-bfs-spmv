// push_omp.h
//
// Parallel breadth first search, push direction only, using OpenMP threads on a
// graph in CSR form (row_ptr and col_idx). Written from the description of a
// level synchronous search. It does not use the sequential code, except that
// both share the input validation in graph_check.h.
//
// Inputs
//   row_ptr   n + 1 offsets; the neighbors of vertex u are col_idx[row_ptr[u]]
//             up to but not including col_idx[row_ptr[u + 1]].
//   col_idx   the neighbor lists, one after the other.
//   n         the number of vertices.
//   source    the vertex to start from.
//   threads   the number of OpenMP threads to use (at least 1). It is passed in
//             here and is not read from the environment.
//   schedule  how the threads split the frontier (see PushSchedule).
//   chunk     the chunk size for the schedule; 0 means the OpenMP default.
//
// Checks: the input is checked with check_csr_input before any work is done. A
// vertex count above 2147483647 is also rejected (levels and parents are signed
// 32 bit numbers), and so is a thread count below 1.
//
// Outputs (see PushOmpResult)
//   level[v]   number of edges on a shortest path from source, -1 if v cannot
//              be reached. The level array is the same on every run, whatever
//              the thread count and the schedule.
//   parent[v]  a vertex one level above v with an edge to v. The source is its
//              own parent, and unreached vertices hold -1. Which parent is
//              chosen can differ from run to run, because the thread that gets
//              to a vertex first wins. The parents always form a valid tree.

#ifndef PUSH_OMP_H
#define PUSH_OMP_H

#include <cstdint>
#include <string>
#include <vector>

// How the threads split the frontier list among themselves.
enum PushSchedule {
  PUSH_STATIC,   // equal pieces, handed out once before the loop starts
  PUSH_DYNAMIC   // pieces handed out one by one to whichever thread is free
};

struct PushOmpResult {
  bool ok = false;               // true if the input was accepted
  std::string error;             // the reason, if the input was rejected
  std::vector<int32_t> level;    // as described above
  std::vector<int32_t> parent;   // as described above
};

PushOmpResult push_omp(const std::vector<uint32_t>& row_ptr,
                       const std::vector<uint32_t>& col_idx, uint32_t n,
                       uint32_t source, int threads, PushSchedule schedule,
                       int chunk);

#endif  // PUSH_OMP_H
