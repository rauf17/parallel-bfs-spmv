// pull.cpp
//
// Parallel pull breadth first search with OpenMP and a 64-bit frontier bitmap.
//
// Method, one level at a time:
//   1. The current frontier is stored as a 64-bit bitmap (cur_bitmap), with
//      ceil(n / 64) words.
//   2. Threads iterate over the 64-bit words of the next frontier bitmap.
//      Because each word covers 64 consecutive vertices and schedule chunks are
//      aligned to multiples of 64 vertices (at least 1 word = 64 vertices),
//      no two threads ever write to the same uint64_t word, so no atomics are
//      needed.
//   3. For each unvisited vertex v in a word, the owning thread scans v's
//      incoming neighbors in CSC (t_row_ptr, t_col_idx). As soon as it finds a
//      neighbor u in cur_bitmap, it sets level[v] and parent[v], sets v's bit
//      in the word, and breaks early.
//   4. The search stops when no bits are set in next_bitmap.

#include "pull.h"

#include <omp.h>

#include <algorithm>

#include "graph_check.h"

static const uint32_t MAX_VERTICES = 2147483647u;

PullOmpResult pull_omp(const std::vector<uint32_t>& t_row_ptr,
                       const std::vector<uint32_t>& t_col_idx, uint32_t n,
                       uint32_t source, int threads, PushSchedule schedule,
                       int chunk_vertices) {
  PullOmpResult result;

  if (threads < 1) {
    result.error = "thread count is less than 1";
    return result;
  }
  if (n > MAX_VERTICES) {
    result.error =
        "n is larger than 2147483647, too large for 32 bit signed levels";
    return result;
  }
  result.error = check_csr_input(t_row_ptr, t_col_idx, n, source);
  if (!result.error.empty()) {
    return result;
  }

  result.ok = true;
  result.level.assign(n, -1);
  result.parent.assign(n, -1);

  const uint32_t num_words = (n + 63u) / 64u;
  std::vector<uint64_t> bitmap_a(num_words, 0ULL);
  std::vector<uint64_t> bitmap_b(num_words, 0ULL);

  // Initialize frontier with the source vertex.
  result.level[source] = 0;
  result.parent[source] = static_cast<int32_t>(source);
  bitmap_a[source >> 6u] |= (1ULL << (source & 63u));

  // Enforce chunk size as a multiple of 64 vertices (in units of 64-bit words).
  int word_chunk = 1;
  if (chunk_vertices > 0) {
    int aligned_vertices = ((chunk_vertices + 63) / 64) * 64;
    word_chunk = aligned_vertices / 64;
  }

  omp_sched_t old_kind;
  int old_chunk;
  omp_get_schedule(&old_kind, &old_chunk);
  omp_set_schedule(
      schedule == PUSH_STATIC ? omp_sched_static : omp_sched_dynamic,
      word_chunk);

  int32_t* const level = result.level.data();
  int32_t* const parent = result.parent.data();
  const uint32_t* const trp = t_row_ptr.data();
  const uint32_t* const tci = t_col_idx.data();
  uint64_t* bitmaps[2] = {bitmap_a.data(), bitmap_b.data()};

  bool active = true;
  int which = 0;
  int32_t depth = 0;
  uint32_t discovered = 0;

#pragma omp parallel num_threads(threads)
  {
    while (active) {
      const uint64_t* const cur_bm = bitmaps[which];
      uint64_t* const next_bm = bitmaps[1 - which];

#pragma omp for schedule(runtime) reduction(+ : discovered)
      for (uint32_t w = 0; w < num_words; ++w) {
        uint64_t next_word = 0ULL;
        const uint32_t base_v = w << 6u;
        const uint32_t limit = std::min(64u, n - base_v);

        for (uint32_t b = 0; b < limit; ++b) {
          const uint32_t v = base_v + b;
          if (level[v] != -1) {
            continue;
          }

          const uint32_t begin = trp[v];
          const uint32_t end = trp[v + 1];
          for (uint32_t e = begin; e < end; ++e) {
            const uint32_t u = tci[e];
            if ((cur_bm[u >> 6u] >> (u & 63u)) & 1ULL) {
              level[v] = depth + 1;
              parent[v] = static_cast<int32_t>(u);
              next_word |= (1ULL << b);
              ++discovered;
              break;
            }
          }
        }

        next_bm[w] = next_word;
      }

#pragma omp single
      {
        if (discovered == 0) {
          active = false;
        } else {
          discovered = 0;
          which = 1 - which;
          depth += 1;
        }
      }
    }
  }

  omp_set_schedule(old_kind, old_chunk);
  return result;
}
