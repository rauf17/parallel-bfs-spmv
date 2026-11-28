// spanning_tree.h
//
// The spanning tree of a breadth first search. A breadth first search from a
// source vertex gives every vertex it reaches one parent: the vertex it was
// found from. The source is its own parent. The edges (parent, child) for every
// reached vertex except the source form a tree that spans all the reached
// vertices. This file reads that tree out of the parent array and checks it.
//
// Inputs
//   parent  one entry per vertex. parent[source] is the source itself. A vertex
//           the search did not reach holds -1. This is the parent array that
//           bfs_seq and push_omp return.
//   level   one entry per vertex: the number of edges from the source, and -1
//           for a vertex that was not reached. Used to check the tree.
//   n       the number of vertices.
//   source  the vertex the search started from.
//
// The checks, done before anything is returned:
//   - parent and level both have exactly n entries, and the source is in the
//     range 0 to n - 1;
//   - parent[source] is the source, and level[source] is 0;
//   - a vertex is reached in parent exactly when it is reached in level;
//   - the parent of a reached vertex is a vertex in the range 0 to n - 1 that
//     was itself reached, and its level is exactly one less than the level of
//     the vertex. This also rules out cycles, because the level goes down by
//     one at every step toward the source;
//   - the number of edges is the number of reached vertices minus one.
// The checks do not look at the graph, so they cannot tell whether the parent
// edge exists in the graph. Test code checks that separately.

#ifndef SPANNING_TREE_H
#define SPANNING_TREE_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

struct SpanningTreeResult {
  bool ok = false;      // true if the input passed every check
  std::string error;    // the reason, if the input was rejected

  // The tree edges as (parent, child), one for every reached vertex except the
  // source, in increasing order of the child vertex number.
  std::vector<std::pair<uint32_t, uint32_t> > edges;

  // The number of reached vertices, the source included.
  uint32_t reached = 0;
};

SpanningTreeResult build_spanning_tree(const std::vector<int32_t>& parent,
                                       const std::vector<int32_t>& level,
                                       uint32_t n, uint32_t source);

#endif  // SPANNING_TREE_H
