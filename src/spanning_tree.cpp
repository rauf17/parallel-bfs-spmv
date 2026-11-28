// spanning_tree.cpp
//
// Reads the spanning tree out of the parent array of a breadth first search and
// checks it. See spanning_tree.h for the inputs, the checks and the outputs.

#include "spanning_tree.h"

// Builds the list of tree edges (parent, child) from the parent array, after
// checking the parent array against the level array. Inputs and outputs are
// described in spanning_tree.h. On any failed check it returns ok = false with
// the reason, and an empty edge list.
SpanningTreeResult build_spanning_tree(const std::vector<int32_t>& parent,
                                       const std::vector<int32_t>& level,
                                       uint32_t n, uint32_t source) {
  SpanningTreeResult result;

  // The sizes and the source come first, so that nothing is read outside an
  // array later.
  if (parent.size() != n) {
    result.error = "parent does not have n entries";
    return result;
  }
  if (level.size() != n) {
    result.error = "level does not have n entries";
    return result;
  }
  if (source >= n) {
    result.error = "source is not a vertex number in the range 0 to n - 1";
    return result;
  }
  if (parent[source] != static_cast<int32_t>(source)) {
    result.error = "parent of the source is not the source";
    return result;
  }
  if (level[source] != 0) {
    result.error = "level of the source is not 0";
    return result;
  }

  // Check every vertex, and collect the edges as we go.
  std::vector<std::pair<uint32_t, uint32_t> > edges;
  uint32_t reached = 0;
  for (uint32_t v = 0; v < n; ++v) {
    if (level[v] < -1) {
      result.error = "a level is a negative number other than -1";
      return result;
    }
    const bool reached_in_parent = parent[v] != -1;
    const bool reached_in_level = level[v] != -1;
    if (reached_in_parent != reached_in_level) {
      result.error = "parent and level disagree on whether a vertex was reached";
      return result;
    }
    if (!reached_in_parent) {
      continue;
    }
    ++reached;
    if (v == source) {
      continue;  // the source has no parent edge
    }
    const int32_t p = parent[v];
    if (p < 0 || static_cast<uint32_t>(p) >= n) {
      result.error = "a parent is not a vertex number in the range 0 to n - 1";
      return result;
    }
    if (level[p] == -1) {
      result.error = "a parent was not reached";
      return result;
    }
    if (level[p] + 1 != level[v]) {
      result.error = "a parent's level is not one less than its child's level";
      return result;
    }
    edges.push_back(std::make_pair(static_cast<uint32_t>(p), v));
  }

  // A tree on the reached vertices has exactly one edge fewer than vertices.
  if (edges.size() + 1 != reached) {
    result.error = "the number of edges is not the number of reached vertices minus one";
    return result;
  }

  result.ok = true;
  result.reached = reached;
  result.edges = edges;
  return result;
}
