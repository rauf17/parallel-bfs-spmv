// level_counts.cpp
//
// Harness for the alpha and beta tuning. It runs the push kernel (src/push_omp)
// on a graph from one or more sources and writes, for every BFS level, the
// counts the switch decision needs: n_f, m_f, m_u and n. It runs push only and
// does not implement pull. The counts are read off the level array that push
// returns, and that array is first compared with the sequential baseline
// (src/bfs_seq) so a wrong search is never written to the file.
//
// Usage: level_counts GRAPH.txt OUT.csv THREADS SOURCE [SOURCE ...]
// CSV columns: graph,source,level,n_f,m_f,m_u,n,push_ms
//   n_f   vertices at this level
//   m_f   sum of out degrees of those vertices
//   m_u   edges out of vertices not yet visited once this level is visited
//   push_ms  time of the whole push call for this source, repeated on every
//            row of the run. The call includes input checking. It is for
//            checking the harness only and is not a result.

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "bfs_seq.h"
#include "common.h"
#include "graph.h"
#include "push_omp.h"

int main(int argc, char** argv) {
  if (argc < 5) {
    std::fprintf(stderr, "usage: level_counts GRAPH.txt OUT.csv THREADS SOURCE...\n");
    return 2;
  }
  Graph g;
  std::string err = load_edge_list(argv[1], g);
  if (!err.empty()) {
    std::fprintf(stderr, "load failed: %s\n", err.c_str());
    return 1;
  }
  int threads = std::atoi(argv[3]);
  std::FILE* out = std::fopen(argv[2], "w");
  if (!out) {
    std::fprintf(stderr, "cannot open %s\n", argv[2]);
    return 1;
  }
  std::fprintf(out, "graph,source,level,n_f,m_f,m_u,n,push_ms\n");
  for (int a = 4; a < argc; a++) {
    uint32_t src = static_cast<uint32_t>(std::atoi(argv[a]));
    BfsResult ref = bfs_seq(g.row_ptr, g.col_idx, g.n, src);
    auto t0 = std::chrono::steady_clock::now();
    PushOmpResult r = push_omp(g.row_ptr, g.col_idx, g.n, src, threads, PUSH_STATIC, 0);
    auto t1 = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    if (!ref.ok || !r.ok || r.level != ref.level) {
      std::fprintf(stderr, "source %u: push levels differ from the baseline or input rejected\n", src);
      std::fclose(out);
      return 1;
    }
    int32_t maxlevel = -1;
    for (int32_t l : r.level) if (l > maxlevel) maxlevel = l;
    std::vector<uint64_t> nf(maxlevel + 1, 0), mf(maxlevel + 1, 0);
    for (uint32_t v = 0; v < g.n; v++) {
      if (r.level[v] < 0) continue;
      nf[r.level[v]]++;
      mf[r.level[v]] += g.row_ptr[v + 1] - g.row_ptr[v];
    }
    uint64_t visited_edges = 0;
    for (int32_t d = 0; d <= maxlevel; d++) {
      visited_edges += mf[d];
      std::fprintf(out, "%s,%u,%d,%llu,%llu,%llu,%u,%.4f\n", argv[1], src, d,
                   (unsigned long long)nf[d], (unsigned long long)mf[d],
                   (unsigned long long)(g.m - visited_edges), g.n, ms);
    }
  }
  std::fclose(out);
  return 0;
}
