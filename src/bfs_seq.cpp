// bfs_seq.cpp
//
// Sequential breadth first search on a CSR graph. See bfs_seq.h for the full
// description of the inputs, the checks and the outputs.
//
// Method: a queue holds the vertices that have been discovered but whose
// outgoing edges have not been tried yet. The queue is a plain array. The head
// index marks the next vertex to take out, and the tail index marks where the
// next discovered vertex goes. Vertices leave the queue in the order in which
// they entered it, which is what makes the search go level by level. A vertex
// is marked (given a level) when it is discovered, before it enters the queue,
// so it enters the queue once.

#include "bfs_seq.h"

#include "graph_check.h"

// The largest vertex count for which levels and parents fit in a signed 32 bit
// number.
static const uint32_t MAX_VERTICES = 2147483647u;

// Runs breadth first search from one source vertex.
// Inputs: the CSR arrays row_ptr and col_idx, the vertex count n and the
// source vertex. Output: ok, the reason if the input was rejected, and the
// level array, the parent array and the visit order (see bfs_seq.h).
BfsResult bfs_seq(const std::vector<uint32_t>& row_ptr,
                  const std::vector<uint32_t>& col_idx, uint32_t n,
                  uint32_t source) {
  BfsResult result;

  // Reject bad input before anything is allocated or read.
  if (n > MAX_VERTICES) {
    result.error = "n is larger than 2147483647, too large for 32 bit signed levels";
    return result;
  }
  result.error = check_csr_input(row_ptr, col_idx, n, source);
  if (!result.error.empty()) {
    return result;
  }
  result.ok = true;
  result.level.assign(n, -1);
  result.parent.assign(n, -1);

  // The queue: a plain array with a head index (next vertex to take out) and a
  // tail index (next free place). It is large enough for every vertex, because
  // each vertex enters it at most once.
  std::vector<uint32_t> queue(n, 0);
  uint32_t head = 0;
  uint32_t tail = 0;

  // Discover the source: level 0, its own parent, and the first in the queue.
  result.level[source] = 0;
  result.parent[source] = static_cast<int32_t>(source);
  queue[tail++] = source;

  while (head < tail) {
    // Take the oldest vertex out of the queue and try all its outgoing edges.
    const uint32_t u = queue[head++];
    for (uint32_t e = row_ptr[u]; e < row_ptr[u + 1]; ++e) {
      const uint32_t v = col_idx[e];
      if (result.level[v] == -1) {
        // v is new: it is one level deeper than u, and u is its parent.
        result.level[v] = result.level[u] + 1;
        result.parent[v] = static_cast<int32_t>(u);
        queue[tail++] = v;
      }
    }
  }

  // The vertices that went through the queue, in order, are the visit order.
  result.visit_order.assign(queue.begin(), queue.begin() + tail);
  return result;
}
