// graph_check.h
//
// Input validation shared by the sequential graph searches (depth first search
// and breadth first search). It has one job: make sure that a CSR graph and a
// source vertex fit together, so that a search can never read outside its
// arrays.

#ifndef GRAPH_CHECK_H
#define GRAPH_CHECK_H

#include <cstdint>
#include <string>
#include <vector>

// Checks a directed graph in compressed sparse row (CSR) form and a source
// vertex.
//
// Inputs:
//   row_ptr  CSR row pointers, expected to have n + 1 entries.
//   col_idx  CSR column indices, one entry per edge.
//   n        the number of vertices.
//   source   the vertex where a search will start.
//
// The input is valid only if all of these hold:
//   - row_ptr has exactly n + 1 entries;
//   - the source is in the range 0 to n - 1;
//   - row_ptr[0] is 0;
//   - row_ptr never decreases from one entry to the next;
//   - row_ptr[n] equals the number of entries in col_idx;
//   - every entry of col_idx is in the range 0 to n - 1.
// The cost is one pass over row_ptr and col_idx, so it is proportional to n
// plus the number of edges. Vertex numbers are unsigned 32 bit values, so a
// negative number that was converted to this type becomes a very large value
// and fails the last check.
//
// Output: an empty string if the input is valid, otherwise a short reason in
// plain English for the first problem found. Nothing is read outside the
// arrays, whatever the input.
std::string check_csr_input(const std::vector<uint32_t>& row_ptr,
                            const std::vector<uint32_t>& col_idx, uint32_t n,
                            uint32_t source);

#endif  // GRAPH_CHECK_H
