// oracle.h
//
// Independent sequential queue-based BFS oracle and level-array verifier.
// Used to verify correctness of parallel BFS kernels (push, pull, and
// direction-switching) by comparing shortest-path level arrays.

#ifndef ORACLE_H
#define ORACLE_H

#include <cstdint>
#include <string>
#include <vector>

struct OracleResult {
  bool ok = false;
  std::string error;
  std::vector<int32_t> level;
  std::vector<int32_t> parent;
};

// Runs an independent standard std::queue BFS from source on CSR arrays.
OracleResult bfs_oracle(const std::vector<uint32_t>& row_ptr,
                        const std::vector<uint32_t>& col_idx, uint32_t n,
                        uint32_t source);

// Compares candidate_level against expected_level for every vertex.
// Returns an empty string if all levels match, or a plain-English description
// of the first mismatch found.
std::string check_bfs_levels(const std::vector<int32_t>& expected_level,
                             const std::vector<int32_t>& candidate_level);

#endif  // ORACLE_H
