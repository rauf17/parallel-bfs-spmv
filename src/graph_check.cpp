// graph_check.cpp
//
// Input validation shared by the sequential searches. See graph_check.h for
// the full list of checks.

#include "graph_check.h"

#include <cstddef>

// Checks that the CSR arrays, the vertex count and the source fit together.
// Purpose: make sure a search can never read outside the arrays.
// Inputs: the CSR arrays row_ptr and col_idx, the vertex count n and the
// source vertex.
// Output: an empty string if the input is valid, otherwise a short reason in
// plain English for the first problem found.
std::string check_csr_input(const std::vector<uint32_t>& row_ptr,
                            const std::vector<uint32_t>& col_idx, uint32_t n,
                            uint32_t source) {
  if (row_ptr.size() != static_cast<std::size_t>(n) + 1) {
    return "row_ptr does not have n + 1 entries";
  }
  if (source >= n) {
    return "source is not a vertex number in the range 0 to n - 1";
  }
  if (row_ptr[0] != 0) {
    return "row_ptr[0] is not 0";
  }
  for (uint32_t u = 0; u < n; ++u) {
    if (row_ptr[u] > row_ptr[u + 1]) {
      return "row_ptr decreases";
    }
  }
  if (row_ptr[n] != col_idx.size()) {
    return "row_ptr[n] does not equal the number of edges in col_idx";
  }
  for (std::size_t e = 0; e < col_idx.size(); ++e) {
    if (col_idx[e] >= n) {
      return "col_idx has an entry outside the range 0 to n - 1";
    }
  }
  return std::string();
}
