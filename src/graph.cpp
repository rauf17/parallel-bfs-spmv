// graph.cpp
//
// Reading a text edge list and building the CSR and CSC arrays.
//
// File format:
//   - Blank lines and lines that start with '#' are skipped.
//   - The first data line is "n m": the vertex count and the edge count.
//   - Each later data line is "u v": one directed edge from u to v.
//   - Vertices are numbered 0 to n - 1, and the file must hold exactly m edges.

#include "graph.h"

#include <fstream>

#include "graph_check.h"

// The largest value that fits in the 32 bit unsigned type used for vertex
// numbers and edge counts.
static const unsigned long long MAX_U32 = 4294967295ULL;

// Reads the whitespace separated numbers on one line into out. Returns false if
// the line holds anything that is not a plain unsigned decimal number (a sign,
// a letter, a number with more than 20 digits) or a number above the 32 bit
// limit.
static bool parse_numbers(const std::string& line, std::vector<unsigned long long>& out) {
  out.clear();
  size_t i = 0;
  const size_t len = line.size();
  while (i < len) {
    // Skip spaces, tabs and the carriage return of a Windows line ending.
    while (i < len && (line[i] == ' ' || line[i] == '\t' || line[i] == '\r')) {
      ++i;
    }
    if (i >= len) {
      break;
    }
    unsigned long long value = 0;
    size_t digits = 0;
    while (i < len && line[i] >= '0' && line[i] <= '9') {
      if (digits >= 10) {
        return false;  // more than 10 digits is above the 32 bit limit
      }
      value = value * 10 + static_cast<unsigned long long>(line[i] - '0');
      ++digits;
      ++i;
    }
    if (digits == 0 || value > MAX_U32) {
      return false;  // not a number, or too large
    }
    // A number must end at a space, a tab, a carriage return or the line end.
    if (i < len && line[i] != ' ' && line[i] != '\t' && line[i] != '\r') {
      return false;
    }
    out.push_back(value);
  }
  return true;
}

// Builds the CSR arrays from a list of edges by counting sort on the source.
// See graph.h.
std::string build_csr(const std::vector<Edge>& edges, uint32_t n, Graph& g) {
  if (n == 0) {
    return "n is 0, the graph has no vertices";
  }
  if (edges.size() > MAX_U32) {
    return "there are more edges than fit in a 32 bit count";
  }
  // Check every vertex number first, so that nothing is read outside an array.
  for (size_t i = 0; i < edges.size(); ++i) {
    if (edges[i].first >= n || edges[i].second >= n) {
      return "an edge has a vertex number outside the range 0 to n - 1";
    }
  }

  g.n = n;
  g.m = static_cast<uint32_t>(edges.size());
  g.t_row_ptr.clear();
  g.t_col_idx.clear();

  // Count the outgoing edges of each vertex, one place to the right, so that
  // adding them up turns the counts into start positions.
  g.row_ptr.assign(static_cast<size_t>(n) + 1, 0);
  for (size_t i = 0; i < edges.size(); ++i) {
    g.row_ptr[edges[i].first + 1] += 1;
  }
  for (uint32_t u = 0; u < n; ++u) {
    g.row_ptr[u + 1] += g.row_ptr[u];
  }

  // Place each edge at the next free position of its source vertex. Going
  // through the edges in file order keeps the neighbor order stable.
  g.col_idx.assign(edges.size(), 0);
  std::vector<uint32_t> next(g.row_ptr.begin(), g.row_ptr.end() - 1);
  for (size_t i = 0; i < edges.size(); ++i) {
    g.col_idx[next[edges[i].first]++] = edges[i].second;
  }
  return std::string();
}

// Builds the transpose (CSC) arrays from the CSR arrays. See common.h.
std::string build_csc(Graph& g) {
  // The CSR arrays must be sound before they are read. The source argument is
  // only needed by the checker, and 0 is always a vertex when n is at least 1.
  if (g.n == 0) {
    return "n is 0, the graph has no vertices";
  }
  std::string reason = check_csr_input(g.row_ptr, g.col_idx, g.n, 0);
  if (!reason.empty()) {
    return reason;
  }

  // Count the incoming edges of each vertex, then turn the counts into start
  // positions, exactly as for the CSR arrays.
  g.t_row_ptr.assign(static_cast<size_t>(g.n) + 1, 0);
  for (size_t e = 0; e < g.col_idx.size(); ++e) {
    g.t_row_ptr[g.col_idx[e] + 1] += 1;
  }
  for (uint32_t v = 0; v < g.n; ++v) {
    g.t_row_ptr[v + 1] += g.t_row_ptr[v];
  }

  // Go through the sources in increasing order, so that the incoming neighbors
  // of every vertex end up in increasing source order.
  g.t_col_idx.assign(g.col_idx.size(), 0);
  std::vector<uint32_t> next(g.t_row_ptr.begin(), g.t_row_ptr.end() - 1);
  for (uint32_t u = 0; u < g.n; ++u) {
    for (uint32_t e = g.row_ptr[u]; e < g.row_ptr[u + 1]; ++e) {
      g.t_col_idx[next[g.col_idx[e]]++] = u;
    }
  }
  return std::string();
}

// Reads the edge list file and fills g. See common.h and the format at the top
// of this file.
std::string load_edge_list(const std::string& path, Graph& g) {
  std::ifstream in(path.c_str());
  if (!in) {
    return "the file could not be opened";
  }

  std::string line;
  std::vector<unsigned long long> numbers;
  bool have_header = false;
  uint32_t n = 0;
  uint32_t m = 0;
  std::vector<Edge> edges;

  while (std::getline(in, line)) {
    // Find the first character that is not a space, to skip blank lines and
    // comment lines.
    size_t first = line.find_first_not_of(" \t\r");
    if (first == std::string::npos || line[first] == '#') {
      continue;
    }
    if (!parse_numbers(line, numbers)) {
      return have_header ? "an edge line holds something that is not a number from 0 to 4294967295"
                         : "the header line is not two numbers (n and m)";
    }
    if (!have_header) {
      if (numbers.size() != 2) {
        return "the header line is not two numbers (n and m)";
      }
      n = static_cast<uint32_t>(numbers[0]);
      m = static_cast<uint32_t>(numbers[1]);
      if (n == 0) {
        return "the header says n is 0, the graph has no vertices";
      }
      have_header = true;
      continue;
    }
    if (numbers.size() != 2) {
      return "an edge line does not hold exactly two numbers";
    }
    if (numbers[0] >= n || numbers[1] >= n) {
      return "an edge has a vertex number outside the range 0 to n - 1";
    }
    if (edges.size() >= m) {
      return "the file has more edges than the header says";
    }
    edges.push_back(Edge(static_cast<uint32_t>(numbers[0]), static_cast<uint32_t>(numbers[1])));
  }

  if (!have_header) {
    return "the file has no header line (n and m)";
  }
  if (edges.size() != m) {
    return "the file has fewer edges than the header says";
  }

  std::string reason = build_csr(edges, n, g);
  if (!reason.empty()) {
    return reason;
  }
  // Final check of the finished CSR arrays, before they are used for anything.
  reason = check_csr_input(g.row_ptr, g.col_idx, g.n, 0);
  if (!reason.empty()) {
    return reason;
  }
  return build_csc(g);
}
