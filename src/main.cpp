// main.cpp
//
// Command-line entry point for running and benchmarking sequential and OpenMP
// BFS kernels (seq, push, pull, switch) on CSR/CSC graphs.

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "bfs_seq.h"
#include "common.h"
#include "direction_switch.h"
#include "oracle.h"
#include "pull.h"
#include "push_omp.h"
#include "timer.h"

namespace {

void print_usage(const char* prog) {
  std::cerr
      << "Usage: " << prog
      << " --graph <path> [--source <v>] [--mode seq|push|pull|switch]\n"
      << "              [--threads <t>] [--schedule static|dynamic]\n"
      << "              [--chunk <c>] [--repeats <r>] [--alpha <a>] [--beta <b>]\n"
      << "              [--csv]\n";
}

bool parse_uint32(const std::string& s, uint32_t& out) {
  if (s.empty() || s[0] == '-') {
    return false;
  }
  char* end = nullptr;
  unsigned long val = std::strtoul(s.c_str(), &end, 10);
  if (end == s.c_str() || *end != '\0' || val > 2147483647UL) {
    return false;
  }
  out = static_cast<uint32_t>(val);
  return true;
}

bool parse_int(const std::string& s, int& out) {
  if (s.empty()) {
    return false;
  }
  char* end = nullptr;
  long val = std::strtol(s.c_str(), &end, 10);
  if (end == s.c_str() || *end != '\0') {
    return false;
  }
  out = static_cast<int>(val);
  return true;
}

}  // namespace

int main(int argc, char* argv[]) {
  std::string graph_path;
  uint32_t source = 0;
  std::string mode = "switch";
  int threads = 4;
  std::string schedule_str = "dynamic";
  int chunk = 64;
  int repeats = 5;
  uint32_t alpha = 14;
  uint32_t beta = 24;
  bool csv_output = false;

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--help" || arg == "-h") {
      print_usage(argv[0]);
      return 0;
    } else if (arg == "--csv") {
      csv_output = true;
    } else if (arg == "--graph" && i + 1 < argc) {
      graph_path = argv[++i];
    } else if (arg == "--source" && i + 1 < argc) {
      if (!parse_uint32(argv[++i], source)) {
        std::cerr << "Error: invalid --source value\n";
        return 1;
      }
    } else if (arg == "--mode" && i + 1 < argc) {
      mode = argv[++i];
    } else if (arg == "--threads" && i + 1 < argc) {
      if (!parse_int(argv[++i], threads) || threads < 1) {
        std::cerr << "Error: --threads must be >= 1\n";
        return 1;
      }
    } else if (arg == "--schedule" && i + 1 < argc) {
      schedule_str = argv[++i];
    } else if (arg == "--chunk" && i + 1 < argc) {
      if (!parse_int(argv[++i], chunk) || chunk < 0) {
        std::cerr << "Error: --chunk must be >= 0\n";
        return 1;
      }
    } else if (arg == "--repeats" && i + 1 < argc) {
      if (!parse_int(argv[++i], repeats) || repeats < 5) {
        std::cerr << "Error: --repeats must be >= 5\n";
        return 1;
      }
    } else if (arg == "--alpha" && i + 1 < argc) {
      if (!parse_uint32(argv[++i], alpha) || alpha < 1) {
        std::cerr << "Error: --alpha must be >= 1\n";
        return 1;
      }
    } else if (arg == "--beta" && i + 1 < argc) {
      if (!parse_uint32(argv[++i], beta) || beta < 1) {
        std::cerr << "Error: --beta must be >= 1\n";
        return 1;
      }
    } else {
      std::cerr << "Error: unknown or incomplete argument: " << arg << "\n";
      print_usage(argv[0]);
      return 1;
    }
  }

  if (graph_path.empty()) {
    std::cerr << "Error: --graph <path> is required\n";
    print_usage(argv[0]);
    return 1;
  }

  if (mode != "seq" && mode != "push" && mode != "pull" && mode != "switch") {
    std::cerr << "Error: --mode must be one of seq, push, pull, switch\n";
    return 1;
  }

  PushSchedule sched;
  if (schedule_str == "static") {
    sched = PUSH_STATIC;
  } else if (schedule_str == "dynamic") {
    sched = PUSH_DYNAMIC;
  } else {
    std::cerr << "Error: --schedule must be static or dynamic\n";
    return 1;
  }

  Graph g;
  std::string load_err = load_edge_list(graph_path, g);
  if (!load_err.empty()) {
    std::cerr << "Error loading graph: " << load_err << "\n";
    return 1;
  }

  if (source >= g.n) {
    std::cerr << "Error: source " << source << " out of range [0, " << g.n - 1
              << "]\n";
    return 1;
  }

  // Run independent oracle once to verify correctness of the measured kernel.
  OracleResult oracle = bfs_oracle(g.row_ptr, g.col_idx, g.n, source);
  if (!oracle.ok) {
    std::cerr << "Oracle error: " << oracle.error << "\n";
    return 1;
  }

  std::vector<int32_t> candidate_level;
  bool kernel_ok = false;
  std::string kernel_err;
  uint32_t push_lvls = 0;
  uint32_t pull_lvls = 0;
  int effective_threads = (mode == "seq") ? 1 : threads;

  TimingStats stats = benchmark_kernel(
      [&]() {
        if (mode == "seq") {
          BfsResult r = bfs_seq(g.row_ptr, g.col_idx, g.n, source);
          kernel_ok = r.ok;
          kernel_err = r.error;
          candidate_level = std::move(r.level);
        } else if (mode == "push") {
          PushOmpResult r =
              push_omp(g.row_ptr, g.col_idx, g.n, source, threads, sched, chunk);
          kernel_ok = r.ok;
          kernel_err = r.error;
          candidate_level = std::move(r.level);
        } else if (mode == "pull") {
          PullOmpResult r = pull_omp(g.t_row_ptr, g.t_col_idx, g.n, source,
                                     threads, sched, chunk);
          kernel_ok = r.ok;
          kernel_err = r.error;
          candidate_level = std::move(r.level);
        } else {
          DirectionSwitchResult r = direction_switch_bfs(
              g, source, threads, sched, chunk, alpha, beta);
          kernel_ok = r.ok;
          kernel_err = r.error;
          push_lvls = r.push_levels;
          pull_lvls = r.pull_levels;
          candidate_level = std::move(r.level);
        }
      },
      repeats);

  if (!kernel_ok) {
    std::cerr << "Kernel error: " << kernel_err << "\n";
    return 1;
  }

  std::string cmp_err = check_bfs_levels(oracle.level, candidate_level);
  if (!cmp_err.empty()) {
    std::cerr << "Verification FAILED: " << cmp_err << "\n";
    return 1;
  }

  uint64_t visited_count = 0;
  for (int32_t lvl : candidate_level) {
    if (lvl >= 0) {
      ++visited_count;
    }
  }

  std::cout << std::fixed << std::setprecision(4);
  if (csv_output) {
    // graph,n,m,source,mode,threads,schedule,chunk,alpha,beta,repeats,min_ms,median_ms,max_ms,visited,push_levels,pull_levels
    std::cout << graph_path << "," << g.n << "," << g.m << "," << source << ","
              << mode << "," << effective_threads << "," << schedule_str << ","
              << chunk << "," << alpha << "," << beta << "," << stats.repeats
              << "," << stats.min_ms << "," << stats.median_ms << ","
              << stats.max_ms << "," << visited_count << "," << push_lvls << ","
              << pull_lvls << "\n";
  } else {
    std::cout << "Graph:     " << graph_path << " (n=" << g.n << ", m=" << g.m
              << ")\n"
              << "Mode:      " << mode << " | threads=" << effective_threads
              << " | schedule=" << schedule_str << " | chunk=" << chunk << "\n"
              << "Visited:   " << visited_count << "/" << g.n
              << " (verified against oracle)\n";
    if (mode == "switch") {
      std::cout << "Switch:    alpha=" << alpha << ", beta=" << beta
                << " (push_levels=" << push_lvls
                << ", pull_levels=" << pull_lvls << ")\n";
    }
    std::cout << "Timing (" << stats.repeats << " runs): "
              << "min=" << stats.min_ms << " ms, "
              << "median=" << stats.median_ms << " ms, "
              << "max=" << stats.max_ms << " ms\n";
  }

  return 0;
}
