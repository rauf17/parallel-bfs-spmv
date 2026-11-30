// oracle.cpp
//
// Independent queue-based BFS reference and level checker.

#include "oracle.h"

#include <limits>
#include <queue>

#include "graph_check.h"

OracleResult bfs_oracle(const std::vector<uint32_t>& row_ptr,
                        const std::vector<uint32_t>& col_idx, uint32_t n,
                        uint32_t source) {
  OracleResult res;

  if (n > static_cast<uint32_t>(std::numeric_limits<int32_t>::max())) {
    res.error = "vertex count exceeds signed 32-bit limit";
    return res;
  }

  std::string err = check_csr_input(row_ptr, col_idx, n, source);
  if (!err.empty()) {
    res.error = err;
    return res;
  }

  res.level.assign(n, -1);
  res.parent.assign(n, -1);

  std::queue<uint32_t> q;
  res.level[source] = 0;
  res.parent[source] = static_cast<int32_t>(source);
  q.push(source);

  while (!q.empty()) {
    uint32_t u = q.front();
    q.pop();

    int32_t next_lvl = res.level[u] + 1;
    uint32_t begin = row_ptr[u];
    uint32_t end = row_ptr[u + 1];

    for (uint32_t idx = begin; idx < end; ++idx) {
      uint32_t v = col_idx[idx];
      if (res.level[v] == -1) {
        res.level[v] = next_lvl;
        res.parent[v] = static_cast<int32_t>(u);
        q.push(v);
      }
    }
  }

  res.ok = true;
  return res;
}

std::string check_bfs_levels(const std::vector<int32_t>& expected_level,
                             const std::vector<int32_t>& candidate_level) {
  if (expected_level.size() != candidate_level.size()) {
    return "level array size mismatch: expected " +
           std::to_string(expected_level.size()) + ", got " +
           std::to_string(candidate_level.size());
  }

  for (size_t v = 0; v < expected_level.size(); ++v) {
    if (expected_level[v] != candidate_level[v]) {
      return "level mismatch at vertex " + std::to_string(v) + ": expected " +
             std::to_string(expected_level[v]) + ", got " +
             std::to_string(candidate_level[v]);
    }
  }

  return "";
}
