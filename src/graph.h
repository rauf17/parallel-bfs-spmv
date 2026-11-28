// graph.h
//
// Building the CSR arrays from a list of edges. load_edge_list and build_csc are
// declared in common.h. This header adds the CSR builder on its own, so it can
// be used without reading a file.

#ifndef GRAPH_H
#define GRAPH_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "common.h"

// One directed edge: the first number is the source vertex, the second is the
// destination vertex.
typedef std::pair<uint32_t, uint32_t> Edge;

// Builds the CSR arrays of g (n, m, row_ptr, col_idx) from a list of edges on
// n vertices, by counting sort on the source vertex. The sort is stable, so the
// neighbors of a vertex appear in the order in which its edges are listed.
// Any CSR or CSC arrays that g held before are replaced or cleared.
// Returns an empty string on success, otherwise the reason it failed (n is 0,
// an edge has a vertex outside 0 to n - 1, or there are too many edges).
std::string build_csr(const std::vector<Edge>& edges, uint32_t n, Graph& g);

#endif  // GRAPH_H
