# 2. Selected Scope and Complexity

All page numbers in this section are PDF page numbers of the paper (p. 1 to p. 10).

Final timings are measured on Saleh Mubashar's Mac. Abdul Rauf's 2 core Windows laptop is for debugging and correctness only. The Mac's core and thread counts are not yet recorded, so test thread counts are set once known. With few cores, speedup may stay below 2. The guide accepts modest speedup if measured correctly and explained (guide, Section 10).

## 2.1 What We Implement

The input is an unweighted directed graph read from a text edge list and stored in Compressed Sparse Row (CSR) form: an array row_ptr of length n + 1 and an array col_idx of length m, where n is the number of vertices and m the number of edges. The outgoing neighbors of vertex u occupy positions row_ptr[u] to row_ptr[u+1] − 1 of col_idx. We also store the transpose in Compressed Sparse Column (CSC) form, listing each vertex's incoming neighbors for pull.

The baseline is a sequential, level synchronous, single source BFS written as repeated sparse matrix vector products over the Boolean operations OR and AND, following the paper's matrix view of BFS (p. 3). Each level computes y = A^T x in push form, where x is the frontier, then removes visited vertices with a mask, and the output is every vertex's BFS level. A queue based BFS is the correctness oracle.

The parallel version uses OpenMP. In push, threads share the frontier, each writes new vertices into its own next frontier buffer, and an atomic test and set on the visited array ensures each vertex is claimed once. In pull, threads share the unvisited vertices, and each vertex scans its incoming neighbors until it finds one in the frontier. Pull needs no atomics, because each thread writes only its own vertices. We add a switch between push and pull at each level, which is prior work (Beamer et al., 2012, TO VERIFY). Our part is its OpenMP design, a static versus dynamic scheduling study, and threshold tuning on our own graphs.

## 2.2 What We Exclude

| Item | In or out | Reason |
|---|---|---|
| CSR and CSC built from an edge list | In | Needed for push and pull |
| Sequential Boolean SpMV BFS and queue BFS oracle | In | Baseline and correctness reference |
| OpenMP push, OpenMP pull, direction switch | In | Parallel version and contribution |
| GraphBLAS libraries (SuiteSparse:GraphBLAS, LAGraph) | Out | Cloning or repackaging a repository does not count as the project's contribution (guide, page 1 key rules and Section 8); we name them and do not reuse their code |
| Full GraphBLAS operation set (p. 4) | Out | BFS needs only a matrix vector product and an element wise mask |
| Incidence matrices (p. 4) | Out | Needed only for multigraphs and hypergraphs; our graphs are simple and directed |
| Matrix times matrix products and multisource BFS (p. 4, p. 8) | Out | A different kernel; single source keeps the correctness check simple |
| Weighted edges and shortest paths (p. 3) | Out | Changes the operations and the algorithm, not needed for BFS |
| PageRank (p. 7) | Out | The catalogue allows BFS or PageRank, and we chose BFS |
| Distributed memory, MPI and graph partitioning (p. 8) | Out | We have one shared memory machine and no cluster |
| GPU and OpenCL | Out | No common GPU toolchain across our two machines in the time available |
| SIMD intrinsics | Out | Irregular gathers limit vector gains, and the two machines may use different instruction sets |
| Security and encrypted computation (p. 7) | Out | Unrelated to parallel traversal performance |

## 2.3 Technical Difficulty

Irregular frontiers and load balance. The frontier can grow from one vertex to much of the graph in a few levels and then shrink, so parallelism changes every level. On a power law graph, a few hubs hold many edges, so equal vertex counts per thread give unequal work. An illustrative case, not a measured one: suppose 4 threads share a frontier with 400,000 outgoing edges, one hub holding 200,000 of them. The ideal share is 400,000 / 4 = 100,000 edges, but the hub's thread does at least 200,000, so that level takes at least 200,000 / 100,000 = 2 times the ideal, and its speedup is at most 4 / 2 = 2. This bound applies to that level only. Dynamic scheduling helps with many medium vertices but cannot split a hub.

Atomics in push. Two threads can reach the same vertex in one level, so claiming it needs an atomic test and set. Atomics cost more than plain writes, and when threads target one popular vertex, its cache line bounces between cores (contention). Pull avoids it but may read more edges.

Memory bound behavior. The paper states that sparse graph computations are typically memory bound and that few sparse codes use 80% or more of memory bandwidth (p. 7). Arithmetic intensity (operations per byte moved) makes this concrete. We assume 4 byte vertex indices, a 1 byte visited entry, a 4 byte level entry, an average degree of 16, and one Boolean test per edge examined.

For push, each edge costs 4 bytes to read col_idx and 1 byte to read visited. Row_ptr reads of 8 bytes per frontier vertex, spread over 16 edges, add 8 / 16 = 0.5 bytes. Each newly found vertex writes 9 bytes (1 for visited, 4 for level, 4 for the next frontier), and each vertex is found once, adding 9 × n / m = 9 / 16 = 0.5625 bytes. The total is 4 + 1 + 0.5 + 0.5625 = 6.0625 bytes for 1 operation, an intensity of 1 / 6.0625 ≈ 0.16 operations per byte. Visited is read at random positions, and memory delivers 64 byte cache lines, so if every such read misses the cache, the cost is 4 + 64 + 0.5 + 0.5625 = 69.0625 bytes, about 0.014 operations per byte.

For pull, each edge costs 4 bytes for the incoming neighbor index and 1/8 = 0.125 bytes for one frontier bitmap bit. Row_ptr adds 8 / 16 = 0.5 bytes, and the 5 byte writes (visited and level) per found vertex add 5 / 16 = 0.3125 bytes. The total is 4 + 0.125 + 0.5 + 0.3125 = 4.9375 bytes, about 0.20 operations per byte. For n = 1,000,000 the bitmap is only 1,000,000 / 8 = 125,000 bytes, so it may stay cached. A kernel is memory bound when its intensity is below the machine balance, which is peak operations per second divided by memory bandwidth. We measure the balance on the benchmark machine before claiming that these kernels are memory bound there.

## 2.4 Computational Challenges in Numbers

One full push BFS does O(n + m) work: each vertex enters the frontier once, and each edge is examined once. As a planning example, take n = 1,000,000 and m = 16,000,000; real sizes come after generation. That is about 1,000,000 + 16,000,000 = 17,000,000 steps. Pull can examine more than m edges, since unvisited vertices are rescanned at each pull level.

With 1 MB = 1,000,000 bytes, row_ptr takes (1,000,000 + 1) × 4 = 4,000,004 bytes, about 4 MB, and col_idx takes 16,000,000 × 4 = 64,000,000 bytes (64 MB). CSR needs about 68 MB, and CSR plus CSC needs 2 × 68 = 136 MB. Visited (1 MB), level (4 MB), frontier (4 MB), next frontier (4 MB) and bitmap (0.125 MB) add about 13.1 MB, for a total near 149 MB. This fits in memory but far exceeds a typical laptop processor cache.

Push traffic is 16,000,000 × 6.0625 = 97,000,000 bytes, which at an assumed 10 GB per second takes 97,000,000 / 10,000,000,000 ≈ 0.0097 seconds.

## 2.5 Why This Scope Fits

The project window is about three weeks, 13 November to 4 December 2026, with about 11 days left after this proposal. The code is small: a CSR and CSC builder, one sequential BFS, two parallel kernels, a switch and a timer. Correctness is easy to check: the parallel level array must match the oracle's, starting with a hand checkable 6 vertex graph. The exclusions keep it to what we can finish, test and explain.
