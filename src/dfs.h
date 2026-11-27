// dfs.h
//
// Sequential depth first search on a directed graph stored in compressed
// sparse row (CSR) form. Written by the group from the textbook description of
// depth first search. It is a plain sequential baseline: there is no parallel
// version and no timing code in this file.

#ifndef DFS_H
#define DFS_H

#include <cstdint>
#include <string>
#include <vector>

// Marks a vertex that depth first search did not reach. It is stored in the
// parent array for every vertex that cannot be reached from the source.
const uint32_t DFS_NONE = 0xFFFFFFFFu;

// The result of one depth first search from one source vertex.
struct DfsResult {
  // True if the input was valid and the search ran. False if the input was
  // rejected. When it is false, nothing was searched, error holds the reason,
  // and parent and both orders are empty.
  bool ok = false;

  // A short reason in plain English when the input was rejected. Empty when ok
  // is true.
  std::string error;

  // parent[v] is the vertex from which v was first discovered. The source is
  // its own parent. A vertex that was not reached holds DFS_NONE. The edges
  // (parent[v], v) for all reached vertices other than the source form the
  // depth first search tree. The array has one entry per vertex.
  std::vector<uint32_t> parent;

  // The vertices in the order in which they were discovered, starting with the
  // source. Only reached vertices appear, and each appears once.
  std::vector<uint32_t> discovery_order;

  // The vertices in the order in which they were finished, that is, the order
  // in which the search left them for the last time. Only reached vertices
  // appear, and each appears once. The source is always last.
  std::vector<uint32_t> finish_order;
};

// Runs depth first search from one source vertex.
//
// Purpose: visits every vertex that can be reached from the source, once each,
// following outgoing edges. At each vertex the outgoing neighbors are tried in
// the order in which they are stored in the CSR arrays. The search uses an
// explicit stack, not recursion, so a very long path cannot overflow the
// program stack. Only the vertices reachable from the source are visited, so
// the search does not restart from other vertices.
//
// Inputs:
//   row_ptr  CSR row pointers, with n + 1 entries. The outgoing neighbors of
//            vertex u are col_idx[row_ptr[u]] up to but not including
//            col_idx[row_ptr[u + 1]].
//   col_idx  CSR column indices, one entry per edge.
//   n        the number of vertices.
//   source   the vertex where the search starts.
//
// Checks before the search (one pass over row_ptr and col_idx, so the cost is
// proportional to n plus the number of edges). The input is rejected, with ok
// set to false and a reason in error, if any of these fails:
//   - row_ptr has exactly n + 1 entries;
//   - the source is in the range 0 to n - 1;
//   - row_ptr[0] is 0;
//   - row_ptr never decreases from one entry to the next;
//   - row_ptr[n] equals the number of entries in col_idx;
//   - every entry of col_idx is in the range 0 to n - 1.
// Because the vertex numbers are unsigned 32 bit values, a negative number that
// was converted to this type becomes a very large value and is rejected by the
// last check. A rejected input is never searched and never read out of bounds.
//
// Output: a DfsResult (see above).
DfsResult dfs(const std::vector<uint32_t>& row_ptr,
              const std::vector<uint32_t>& col_idx, uint32_t n,
              uint32_t source);

#endif  // DFS_H
