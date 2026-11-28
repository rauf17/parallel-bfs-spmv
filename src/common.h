// common.h
//
// The graph type shared by all the kernels, and the two functions that fill it.
// It holds data and declarations only. There is no kernel code, no timing and no
// direction switch logic here. A change to this file needs agreement from both
// team members, because every kernel reads these arrays.

#ifndef COMMON_H
#define COMMON_H

#include <cstdint>
#include <string>
#include <vector>

// A directed, unweighted graph stored twice: as CSR (outgoing edges) and as CSC
// (incoming edges, the transpose).
//
// Vertex numbers and edge counts are unsigned 32 bit values, the same type that
// graph_check.h uses, so the arrays can be passed to check_csr_input as they
// are.
struct Graph {
  // The number of vertices. Vertices are numbered 0 to n - 1.
  uint32_t n = 0;

  // The number of directed edges.
  uint32_t m = 0;

  // CSR row pointers, n + 1 entries. The outgoing neighbors of vertex u are
  // col_idx[row_ptr[u]] up to but not including col_idx[row_ptr[u + 1]].
  std::vector<uint32_t> row_ptr;

  // CSR column indices, m entries. The neighbors of one vertex are in the order
  // in which the edges were read.
  std::vector<uint32_t> col_idx;

  // CSC column pointers, n + 1 entries. The incoming neighbors of vertex v are
  // t_col_idx[t_row_ptr[v]] up to but not including t_col_idx[t_row_ptr[v + 1]].
  std::vector<uint32_t> t_row_ptr;

  // CSC row indices, m entries. The incoming neighbors of one vertex are in
  // increasing order of the source vertex number.
  std::vector<uint32_t> t_col_idx;
};

// Reads a text edge list from the file at path and fills the CSR arrays and the
// CSC arrays of g. Returns an empty string on success, otherwise the reason it
// failed. It never crashes on a bad file. See graph.cpp for the file format.
std::string load_edge_list(const std::string& path, Graph& g);

// Builds the transpose (CSC) arrays of g from its CSR arrays. Returns an empty
// string on success, otherwise the reason it failed.
std::string build_csc(Graph& g);

#endif  // COMMON_H
