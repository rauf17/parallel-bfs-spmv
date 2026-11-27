// dfs.cpp
//
// Sequential depth first search on a CSR graph. See dfs.h for the full
// description of the inputs, the checks and the outputs.
//
// Method: the search keeps a stack of the vertices on the current path from the
// source. For every vertex on the stack it also remembers which of its outgoing
// edges it will try next. At each step it looks at the vertex on top of the
// stack:
//   - if that vertex still has an untried outgoing edge, it takes the edge. If
//     the neighbor at the end of the edge is new, the neighbor is discovered
//     and pushed on the stack. Otherwise the edge is ignored.
//   - if that vertex has no untried edge left, it is finished and popped.
// This is the same order of visits as the usual recursive description of depth
// first search, without using the program stack for the recursion.

#include "dfs.h"

#include "graph_check.h"

// Runs depth first search from one source vertex.
// Inputs: the CSR arrays row_ptr and col_idx, the vertex count n and the
// source vertex. Output: ok, the reason if the input was rejected, and the
// parent array, the discovery order and the finish order (see dfs.h).
DfsResult dfs(const std::vector<uint32_t>& row_ptr,
              const std::vector<uint32_t>& col_idx, uint32_t n,
              uint32_t source) {
  DfsResult result;

  // Reject bad input before anything is allocated or read. The checks are shared
  // with the breadth first search (see graph_check.h).
  result.error = check_csr_input(row_ptr, col_idx, n, source);
  if (!result.error.empty()) {
    return result;
  }
  result.ok = true;
  result.parent.assign(n, DFS_NONE);

  // next_edge[u] is the position in col_idx of the next outgoing edge of u that
  // has not been tried yet. It is set when u is discovered.
  std::vector<uint32_t> next_edge(n, 0);

  // The vertices on the current path from the source, deepest vertex last.
  std::vector<uint32_t> stack;

  // Discover the source: it is its own parent and the first vertex discovered.
  result.parent[source] = source;
  result.discovery_order.push_back(source);
  next_edge[source] = row_ptr[source];
  stack.push_back(source);

  while (!stack.empty()) {
    const uint32_t u = stack.back();

    if (next_edge[u] < row_ptr[u + 1]) {
      // u still has an untried edge: take it and move to the next edge.
      const uint32_t v = col_idx[next_edge[u]];
      ++next_edge[u];

      if (result.parent[v] == DFS_NONE) {
        // v is new: discover it from u and go deeper.
        result.parent[v] = u;
        result.discovery_order.push_back(v);
        next_edge[v] = row_ptr[v];
        stack.push_back(v);
      }
    } else {
      // All edges of u are tried: u is finished, so go back to its parent.
      result.finish_order.push_back(u);
      stack.pop_back();
    }
  }

  return result;
}
