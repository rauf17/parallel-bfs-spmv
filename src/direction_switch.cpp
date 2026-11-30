// direction_switch.cpp
//
// Direction-optimizing parallel BFS with OpenMP.
// Starts in push mode on CSR arrays, switches to pull mode on CSC arrays with
// a 64-bit frontier bitmap when m_f * alpha > m_u, and switches back to push
// mode when n_f * beta < n.

#include "direction_switch.h"

#include <omp.h>

#include <algorithm>
#include <atomic>
#include <memory>

#include "graph_check.h"
#include "switch_decision.h"

static const uint32_t MAX_VERTICES = 2147483647u;

DirectionSwitchResult direction_switch_bfs(const Graph& g, uint32_t source,
                                           int threads, PushSchedule schedule,
                                           int chunk, uint64_t alpha,
                                           uint64_t beta) {
  DirectionSwitchResult result;

  if (threads < 1) {
    result.error = "thread count is less than 1";
    return result;
  }
  if (alpha < 1 || beta < 1) {
    result.error = "alpha and beta must be at least 1";
    return result;
  }
  if (g.n > MAX_VERTICES) {
    result.error =
        "n is larger than 2147483647, too large for 32 bit signed levels";
    return result;
  }

  result.error = check_csr_input(g.row_ptr, g.col_idx, g.n, source);
  if (!result.error.empty()) {
    return result;
  }
  std::string csc_err = check_csr_input(g.t_row_ptr, g.t_col_idx, g.n, source);
  if (!csc_err.empty()) {
    result.error = "CSC invalid: " + csc_err;
    return result;
  }

  const uint32_t n = g.n;
  const uint32_t num_words = (n + 63u) / 64u;

  result.ok = true;
  result.level.assign(n, -1);
  result.parent.assign(n, -1);

  // Shared visited array (1 if visited, 0 if unvisited). Used atomically in
  // push mode and updated directly in pull mode.
  std::unique_ptr<std::atomic<uint8_t>[]> visited(new std::atomic<uint8_t>[n]);
  for (uint32_t v = 0; v < n; ++v) {
    visited[v].store(0, std::memory_order_relaxed);
  }

  // Frontier representations: two lists for push mode, two 64-bit bitmaps for
  // pull mode.
  std::vector<uint32_t> list_a(n, 0);
  std::vector<uint32_t> list_b(n, 0);
  uint32_t* const lists[2] = {list_a.data(), list_b.data()};

  std::vector<uint64_t> bitmap_a(num_words, 0ULL);
  std::vector<uint64_t> bitmap_b(num_words, 0ULL);
  uint64_t* const bitmaps[2] = {bitmap_a.data(), bitmap_b.data()};

  std::vector<uint32_t> counts(static_cast<size_t>(threads), 0);
  std::vector<uint32_t> offsets(static_cast<size_t>(threads) + 1, 0);

  // Initialize source vertex.
  visited[source].store(1, std::memory_order_relaxed);
  result.level[source] = 0;
  result.parent[source] = static_cast<int32_t>(source);
  lists[0][0] = source;

  const uint32_t* const rp = g.row_ptr.data();
  const uint32_t* const ci = g.col_idx.data();
  const uint32_t* const trp = g.t_row_ptr.data();
  const uint32_t* const tci = g.t_col_idx.data();
  int32_t* const level = result.level.data();
  int32_t* const parent = result.parent.data();
  std::atomic<uint8_t>* const seen = visited.get();
  uint32_t* const count_array = counts.data();
  uint32_t* const offset_array = offsets.data();

  // Initial edge counts for Beamer's heuristic:
  // m_f = out-edges from current frontier (source)
  // m_u = out-edges from unvisited vertices (total edges minus visited edges)
  uint64_t m_f = static_cast<uint64_t>(rp[source + 1] - rp[source]);
  uint64_t m_u = static_cast<uint64_t>(g.m) - m_f;
  uint32_t frontier_size = 1;
  int which_list = 0;
  int which_bm = 0;
  int32_t depth = 0;
  Direction dir = DIR_PUSH;

  // Align pull word chunks to multiples of 64 vertices (at least 1 word).
  int push_chunk = chunk < 0 ? 0 : chunk;
  int pull_word_chunk = 1;
  if (chunk > 0) {
    pull_word_chunk = ((chunk + 63) / 64);
  }

  omp_sched_t old_kind;
  int old_chunk;
  omp_get_schedule(&old_kind, &old_chunk);
  const omp_sched_t sched_kind =
      (schedule == PUSH_STATIC) ? omp_sched_static : omp_sched_dynamic;

  uint64_t next_mf = 0;
  uint32_t next_nf = 0;

#pragma omp parallel num_threads(threads)
  {
    const int tid = omp_get_thread_num();
    const int nthreads = omp_get_num_threads();
    std::vector<uint32_t> buffer;

    while (frontier_size > 0) {
      if (dir == DIR_PUSH) {
#pragma omp single
        {
          omp_set_schedule(sched_kind, push_chunk);
          result.push_levels += 1;
        }

        const uint32_t* const cur = lists[which_list];
        buffer.clear();

#pragma omp for schedule(runtime) nowait
        for (uint32_t i = 0; i < frontier_size; ++i) {
          const uint32_t u = cur[i];
          for (uint32_t e = rp[u]; e < rp[u + 1]; ++e) {
            const uint32_t v = ci[e];
            if (seen[v].load(std::memory_order_relaxed) == 0) {
              uint8_t expected = 0;
              if (seen[v].compare_exchange_strong(expected, 1)) {
                level[v] = depth + 1;
                parent[v] = static_cast<int32_t>(u);
                buffer.push_back(v);
              }
            }
          }
        }

        count_array[tid] = static_cast<uint32_t>(buffer.size());
#pragma omp barrier

#pragma omp single
        {
          uint32_t running = 0;
          for (int t = 0; t < nthreads; ++t) {
            offset_array[t] = running;
            running += count_array[t];
          }
          offset_array[nthreads] = running;
          next_nf = running;
          next_mf = 0;
        }

        if (next_nf == 0) {
          break;
        }

        uint32_t* const next = lists[1 - which_list];
        const uint32_t start = offset_array[tid];
        uint64_t local_mf = 0;
        for (size_t i = 0; i < buffer.size(); ++i) {
          const uint32_t v = buffer[i];
          next[start + i] = v;
          local_mf += static_cast<uint64_t>(rp[v + 1] - rp[v]);
        }

#pragma omp atomic
        next_mf += local_mf;
#pragma omp barrier

#pragma omp single
        {
          frontier_size = next_nf;
          m_f = next_mf;
          m_u = (m_u >= m_f) ? (m_u - m_f) : 0ULL;
          which_list = 1 - which_list;
          depth += 1;

          Direction next_dir =
              next_direction(m_f, m_u, frontier_size, n, alpha, beta, dir);
          if (next_dir == DIR_PULL) {
            // Convert frontier list into bitmap_a (which_bm = 0)
            std::fill(bitmap_a.begin(), bitmap_a.end(), 0ULL);
            const uint32_t* active_list = lists[which_list];
            for (uint32_t i = 0; i < frontier_size; ++i) {
              const uint32_t v = active_list[i];
              bitmap_a[v >> 6u] |= (1ULL << (v & 63u));
            }
            which_bm = 0;
          }
          dir = next_dir;
        }
      } else {
        // DIR_PULL
#pragma omp single
        {
          omp_set_schedule(sched_kind, pull_word_chunk);
          result.pull_levels += 1;
          next_nf = 0;
          next_mf = 0;
        }

        const uint64_t* const cur_bm = bitmaps[which_bm];
        uint64_t* const next_bm = bitmaps[1 - which_bm];

#pragma omp for schedule(runtime) reduction(+ : next_nf, next_mf)
        for (uint32_t w = 0; w < num_words; ++w) {
          uint64_t next_word = 0ULL;
          const uint32_t base_v = w << 6u;
          const uint32_t limit = std::min(64u, n - base_v);

          for (uint32_t b = 0; b < limit; ++b) {
            const uint32_t v = base_v + b;
            if (seen[v].load(std::memory_order_relaxed) != 0) {
              continue;
            }

            const uint32_t begin = trp[v];
            const uint32_t end = trp[v + 1];
            for (uint32_t e = begin; e < end; ++e) {
              const uint32_t u = tci[e];
              if ((cur_bm[u >> 6u] >> (u & 63u)) & 1ULL) {
                seen[v].store(1, std::memory_order_relaxed);
                level[v] = depth + 1;
                parent[v] = static_cast<int32_t>(u);
                next_word |= (1ULL << b);
                next_nf += 1;
                next_mf += static_cast<uint64_t>(rp[v + 1] - rp[v]);
                break;
              }
            }
          }

          next_bm[w] = next_word;
        }

        if (next_nf == 0) {
          break;
        }

        // Check if we should switch back to DIR_PUSH for the next level.
        Direction next_dir =
            next_direction(next_mf,
                           (m_u >= next_mf) ? (m_u - next_mf) : 0ULL,
                           next_nf, n, alpha, beta, DIR_PULL);

        if (next_dir == DIR_PUSH) {
          // Convert next_bm back into lists[0] in parallel.
          buffer.clear();
#pragma omp for schedule(static) nowait
          for (uint32_t w = 0; w < num_words; ++w) {
            uint64_t word = next_bm[w];
            const uint32_t base_v = w << 6u;
            while (word != 0ULL) {
              uint32_t bit = static_cast<uint32_t>(__builtin_ctzll(word));
              buffer.push_back(base_v + bit);
              word &= (word - 1ULL);
            }
          }

          count_array[tid] = static_cast<uint32_t>(buffer.size());
#pragma omp barrier

#pragma omp single
          {
            uint32_t running = 0;
            for (int t = 0; t < nthreads; ++t) {
              offset_array[t] = running;
              running += count_array[t];
            }
            offset_array[nthreads] = running;
          }

          uint32_t* const target_list = lists[0];
          const uint32_t start = offset_array[tid];
          for (size_t i = 0; i < buffer.size(); ++i) {
            target_list[start + i] = buffer[i];
          }
#pragma omp barrier
        }

#pragma omp single
        {
          frontier_size = next_nf;
          m_f = next_mf;
          m_u = (m_u >= m_f) ? (m_u - m_f) : 0ULL;
          if (next_dir == DIR_PUSH) {
            which_list = 0;
          } else {
            which_bm = 1 - which_bm;
          }
          dir = next_dir;
          depth += 1;
        }
      }
    }
  }

  omp_set_schedule(old_kind, old_chunk);
  return result;
}
