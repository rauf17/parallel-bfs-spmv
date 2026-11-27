// bfs_seq.h
//
// Sequential breadth first search on a directed graph stored in compressed
// sparse row (CSR) form. Written by the group from the textbook description of
// breadth first search. It is our own plain baseline: there is no parallel
// version and no timing code in this file.

#ifndef BFS_SEQ_H
#define BFS_SEQ_H

#include <cstdint>
#include <string>
#include <vector>

// The result of one breadth first search from one source vertex.
struct BfsResult {
  // True if the input was valid and the search ran. False if the input was
  // rejected. When it is false, nothing was searched, error holds the reason,
  // and level, parent and visit_order are empty.
  bool ok = false;

  // A short reason in plain English when the input was rejected. Empty when ok
  // is true.
  std::string error;

  // level[v] is the number of edges on a shortest path from the source to v.
  // The source has level 0. A vertex that was not reached holds -1. The array
  // has one entry per vertex.
  std::vector<int32_t> level;

  // parent[v] is the vertex from which v was first discovered. The source is
  // its own parent. A vertex that was not reached holds -1. The edges
  // (parent[v], v) for all reached vertices other than the source form the
  // breadth first search tree, and level[parent[v]] is one less than level[v].
  // The array has one entry per vertex.
  std::vector<int32_t> parent;

  // The vertices in the order in which they were visited (taken out of the
  // queue), starting with the source. Only reached vertices appear, and each
  // appears once. This is also the order in which they were discovered.
  std::vector<uint32_t> visit_order;
};

// Runs breadth first search from one source vertex.
//
// Purpose: finds the shortest path length, counted in edges, from the source to
// every vertex that can be reached from it, following outgoing edges. The
// search goes level by level: first the source, then everything one edge away,
// then everything two edges away, and so on. It uses a queue kept in a plain
// array with a head index and a tail index. Each vertex enters the queue once.
// At each vertex the outgoing neighbors are tried in the order in which they
// are stored in the CSR arrays.
//
// Inputs:
//   row_ptr  CSR row pointers, with n + 1 entries. The outgoing neighbors of
//            vertex u are col_idx[row_ptr[u]] up to but not including
//            col_idx[row_ptr[u + 1]].
//   col_idx  CSR column indices, one entry per edge.
//   n        the number of vertices. Levels and parents are signed 32 bit
//            numbers, so n must not be larger than 2147483647.
//   source   the vertex where the search starts.
//
// Checks before the search: n is not larger than 2147483647, and the checks
// listed in graph_check.h (shared with the depth first search) all pass. If a
// check fails, ok is false, error holds a short reason, and nothing is searched
// or read out of bounds.
//
// Output: a BfsResult (see above).
BfsResult bfs_seq(const std::vector<uint32_t>& row_ptr,
                  const std::vector<uint32_t>& col_idx, uint32_t n,
                  uint32_t source);

#endif  // BFS_SEQ_H
