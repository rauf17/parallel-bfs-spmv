// push_omp.cpp
//
// Parallel push breadth first search with OpenMP. See push_omp.h for the inputs,
// the checks and the outputs.
//
// Method, one level at a time:
//   1. The frontier is a list of the vertices found at the current level. The
//      threads split this list with an OpenMP loop.
//   2. For each neighbor v of a frontier vertex, a thread first reads visited[v].
//      Only if it is 0 does the thread try to claim v with an atomic compare
//      and swap (0 to 1). Exactly one thread can win. The winner alone writes
//      level[v] and parent[v] and puts v in its own private buffer, so no two
//      threads ever write the same place and no lock is needed.
//   3. When the loop is done, each thread writes the size of its buffer to a
//      shared count array. One thread then turns the counts into start offsets
//      (an exclusive prefix sum).
//   4. Each thread copies its buffer into the next frontier at its own offset,
//      so the pieces do not overlap.
//   5. The next frontier becomes the current one. The search stops when it is
//      empty.

#include "push_omp.h"

#include <omp.h>

#include <atomic>
#include <memory>

#include "graph_check.h"

// The largest vertex count for which levels and parents fit in a signed 32 bit
// number.
static const uint32_t MAX_VERTICES = 2147483647u;

// Runs the parallel push breadth first search from one source vertex.
// Inputs and outputs are described in push_omp.h.
PushOmpResult push_omp(const std::vector<uint32_t>& row_ptr,
                       const std::vector<uint32_t>& col_idx, uint32_t n,
                       uint32_t source, int threads, PushSchedule schedule,
                       int chunk) {
  PushOmpResult result;

  // Reject bad input before anything is allocated or read.
  if (threads < 1) {
    result.error = "thread count is less than 1";
    return result;
  }
  if (n > MAX_VERTICES) {
    result.error = "n is larger than 2147483647, too large for 32 bit signed levels";
    return result;
  }
  result.error = check_csr_input(row_ptr, col_idx, n, source);
  if (!result.error.empty()) {
    return result;
  }
  result.ok = true;
  result.level.assign(n, -1);
  result.parent.assign(n, -1);

  // visited[v] is 1 once some thread has claimed v. It is the only array that
  // several threads can touch at the same time, so it is atomic.
  std::unique_ptr<std::atomic<uint8_t>[]> visited(new std::atomic<uint8_t>[n]);
  for (uint32_t v = 0; v < n; ++v) {
    visited[v].store(0, std::memory_order_relaxed);
  }

  // Two frontier lists, used in turn. Each vertex is claimed once, so a list
  // never needs more than n places.
  std::vector<uint32_t> list_a(n, 0);
  std::vector<uint32_t> list_b(n, 0);
  uint32_t* const lists[2] = {list_a.data(), list_b.data()};

  // Shared by the threads: the size of the next frontier, the buffer size of
  // each thread, and the start offset of each thread in the next frontier.
  uint32_t next_size = 0;
  std::vector<uint32_t> counts(static_cast<size_t>(threads), 0);
  std::vector<uint32_t> offsets(static_cast<size_t>(threads) + 1, 0);

  // Start with the source alone in the frontier.
  visited[source].store(1, std::memory_order_relaxed);
  result.level[source] = 0;
  result.parent[source] = static_cast<int32_t>(source);
  lists[0][0] = source;

  // Hand the schedule to the loop below (schedule(runtime) reads it). The old
  // setting is put back at the end.
  omp_sched_t old_kind;
  int old_chunk;
  omp_get_schedule(&old_kind, &old_chunk);
  omp_set_schedule(schedule == PUSH_STATIC ? omp_sched_static : omp_sched_dynamic,
                   chunk < 0 ? 0 : chunk);

  int32_t* const level = result.level.data();
  int32_t* const parent = result.parent.data();
  const uint32_t* const rp = row_ptr.data();
  const uint32_t* const ci = col_idx.data();
  uint32_t* const count_array = counts.data();
  uint32_t* const offset_array = offsets.data();
  std::atomic<uint8_t>* const seen = visited.get();

#pragma omp parallel num_threads(threads)
  {
    const int tid = omp_get_thread_num();
    const int nthreads = omp_get_num_threads();
    std::vector<uint32_t> buffer;  // this thread's newly claimed vertices
    uint32_t frontier_size = 1;    // size of the current frontier
    int which = 0;                 // which list is the current frontier
    int32_t depth = 0;             // level of the vertices in the current frontier

    while (frontier_size > 0) {
      const uint32_t* cur = lists[which];
      buffer.clear();

      // Step 1 and 2: split the frontier among the threads, claim neighbors.
      // The loop has no barrier at its end; the barrier below does that job.
#pragma omp for schedule(runtime) nowait
      for (uint32_t i = 0; i < frontier_size; ++i) {
        const uint32_t u = cur[i];
        for (uint32_t e = rp[u]; e < rp[u + 1]; ++e) {
          const uint32_t v = ci[e];
          // Cheap plain read first; the costly atomic only if v looks new.
          if (seen[v].load(std::memory_order_relaxed) == 0) {
            uint8_t expected = 0;
            if (seen[v].compare_exchange_strong(expected, 1)) {
              // This thread won v, so only this thread writes its entries.
              level[v] = depth + 1;
              parent[v] = static_cast<int32_t>(u);
              buffer.push_back(v);
            }
          }
        }
      }

      // Step 3: publish the buffer size, then wait until every thread has
      // finished its part of the loop and published its size.
      count_array[tid] = static_cast<uint32_t>(buffer.size());
#pragma omp barrier

      // One thread computes the start offsets (exclusive prefix sum) and the
      // size of the next frontier. The end of a single block is a barrier.
#pragma omp single
      {
        uint32_t running = 0;
        for (int t = 0; t < nthreads; ++t) {
          offset_array[t] = running;
          running += count_array[t];
        }
        offset_array[nthreads] = running;
        next_size = running;
      }

      // Every thread reads the same new size, so all of them stop together.
      frontier_size = next_size;
      if (frontier_size == 0) {
        break;
      }

      // Step 4: copy this thread's buffer into the next frontier at its offset.
      uint32_t* const next = lists[1 - which];
      const uint32_t start = offset_array[tid];
      for (size_t i = 0; i < buffer.size(); ++i) {
        next[start + i] = buffer[i];
      }
      // The next frontier must be complete before anyone starts reading it.
#pragma omp barrier

      // Step 5: the next frontier becomes the current one.
      which = 1 - which;
      depth += 1;
    }
  }

  omp_set_schedule(old_kind, old_chunk);
  return result;
}
