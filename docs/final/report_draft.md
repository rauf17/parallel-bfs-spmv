# Parallel Breadth First Search as Sparse Matrix Vector Products

Final report. Group Vector, Section B. Abdul Rauf and Saleh Mubashar. CS3006 Parallel and Distributed Computing.

Base paper: Kepner, J., Bader, D., Buluç, A., Gilbert, J., Mattson, T., and Meyerhenke, H. (2015). Graphs, Matrices, and the GraphBLAS: Seven Good Reasons. Procedia Computer Science, 51, 2453 to 2462. https://doi.org/10.1016/j.procs.2015.05.353

## 1. Problem and paper summary

Breadth first search (BFS) visits a graph level by level from one source vertex. It is a core operation in graph analysis, and it is hard to run fast in parallel because the amount of work in each level changes, a few vertices can hold most of the edges, and the memory accesses are irregular. The base paper is a position and survey paper. It argues that graph algorithms can be built from a small standard set of sparse matrix operations, called the GraphBLAS, in the same way that dense linear algebra is built on the BLAS. Its central example is that one BFS step is a sparse matrix vector product. If the graph is stored as an adjacency matrix A and the current frontier is a vector x with a 1 at each frontier vertex, then the product of the transposed matrix with x, using logical OR for addition and logical AND for multiplication, marks every vertex one edge further out. Removing the vertices already visited gives the next frontier. The paper also argues that sparse graph kernels are limited by memory bandwidth and not by arithmetic.

The paper proposes no new algorithm and reports no new experiments, and it gives no parallel BFS kernel. Switching between a push step and a pull step at each level is prior work, called direction optimizing BFS, by Beamer, Asanović and Patterson (2012), and it was later studied in a GraphBLAS setting by Yang, Buluç and Owens (2018). We claim neither idea. Our work is an OpenMP implementation on a shared memory machine, with the correctness checks needed to trust it, so that the paper's memory bound argument can be tested on our own measurements.

## 2. Selected core technique and scope

The input is an unweighted directed graph read from a text edge list and stored in compressed sparse row form (CSR): an array row_ptr with n + 1 entries and an array col_idx with m entries, where n is the number of vertices and m the number of edges. The transpose is stored once, after loading, in compressed sparse column form (CSC), so that a pull step can list the incoming neighbors of a vertex. The parallel version uses OpenMP. In a push step the threads share the frontier list, and each thread expands the outgoing edges of its vertices. In a pull step the threads share the unvisited vertices, and each one scans its incoming neighbors until it finds one in the frontier. A direction switch chooses between the two at every level.

We exclude GraphBLAS libraries, weighted graphs and shortest paths, PageRank, MPI and distributed memory, GPUs, SIMD intrinsics, edge based decomposition and multisource BFS. After the proposal we added three small sequential programs that share the same input arrays: a depth first search, a BFS spanning tree, and an input check. They are described in Section 3.

## 3. Baseline and parallel design

The table lists the files in the repository and what each one does. The owner column names the member responsible for the file.

| File | What it does | Owner | Status |
|---|---|---|---|
| src/common.h, src/graph.h, src/graph.cpp | Graph type, edge list reader, CSR builder, CSC builder | Abdul Rauf | Done |
| src/graph_check.h, src/graph_check.cpp | Checks that CSR arrays and a source vertex fit together | Abdul Rauf | Done |
| src/bfs_seq.h, src/bfs_seq.cpp | Sequential queue based BFS: levels, parents, visit order | Abdul Rauf | Done |
| src/dfs.h, src/dfs.cpp | Sequential depth first search with an explicit stack | Abdul Rauf | Done |
| src/spanning_tree.h, src/spanning_tree.cpp | Reads the BFS tree out of the parent array and checks it | Abdul Rauf | Done |
| src/push_omp.h, src/push_omp.cpp | OpenMP push kernel | Abdul Rauf | Done |
| src/oracle.h, src/oracle.cpp | Independent queue based BFS and a level array checker | Saleh Mubashar | Done |
| src/pull.h, src/pull.cpp | OpenMP pull kernel on the CSC arrays with a 64 bit frontier bitmap | Saleh Mubashar | Done |
| src/direction_switch.h, src/direction_switch.cpp | Hybrid push and pull BFS with the direction switch and the list and bitmap conversions | Saleh Mubashar | Done |
| src/timer.h, src/timer.cpp, src/main.cpp | Kernel only timing (minimum, median, maximum) and the bfs_bench command line | Saleh Mubashar | Done |
| scripts/gen_random.py | Random directed graph generator, seeded, no self loops or repeated edges | Abdul Rauf | Done |
| scripts/gen_powerlaw.py | Power law directed graph generator, seeded | Saleh Mubashar | Done |
| scripts/tuning/ | Switch decision function and a per level count harness used to prepare the threshold tuning | Abdul Rauf | Done |

The edge list file starts with one line holding n and m. Each later line is one directed edge. Blank lines and lines that start with a hash sign are skipped. The reader rejects a missing header, a vertex number outside the range 0 to n − 1, and a file whose number of edges differs from the header, and it returns the reason instead of failing. After building the CSR arrays it calls the shared check, and it builds the CSC arrays by a counting sort on the destination vertex, going through the sources in increasing order, so that the incoming neighbors of each vertex are in increasing order.

The sequential baseline is a queue based BFS. The queue is a plain array with a head index and a tail index. A vertex gets its level and its parent at the moment it is first found, so it enters the queue once. The proposal described the baseline as a Boolean sparse matrix vector product. The code does not compute a matrix product, and this report corrects that statement: the matrix view of the paper is how we explain one level, but the sequential code is a queue search that finds the same levels. The same CSR arrays also feed a depth first search that keeps one next edge position for every vertex and uses an explicit stack, so it does not recurse. The BFS spanning tree is the set of edges from the parent of each reached vertex to that vertex. The builder checks the parent array against the level array: the parent of the source is the source, every other reached vertex has a reached parent whose level is exactly one less, and the number of edges is the number of reached vertices minus one.

Pseudocode 1. Sequential queue BFS (summary of src/bfs_seq.cpp)

    1. Give every vertex the unreached mark for its level and its parent.
    2. Set the level of the source to 0 and its parent to itself, and put the source in the queue.
    3. While the queue is not empty:
    4.     Remove the vertex u at the head of the queue.
    5.     For each neighbor w listed in the CSR row of u:
    6.         If w is unreached, give w the level of u plus 1 and the parent u,
    7.             and put w at the tail of the queue.
    8. Return the level array and the parent array.

The GAP Benchmark Suite (Beamer's direction optimizing BFS, in the GAP repository) is used only as a cross check and a reference. We built its BFS unchanged, outside our source folder, ran it on the same graphs and compared the levels with ours. None of its code is in our files. The switch constants in GAP's code are alpha 15 and beta 18 (src/bfs.cc, line 123), and the 2012 paper gives 14 and 24. We start from the values in the paper, report both pairs, and tune on our own graphs. LAGraph was surveyed in the same way and is a reference only.

The push kernel works one level at a time. The frontier is a list, and the threads split it with an OpenMP loop whose schedule and chunk size are passed in as arguments. For each neighbor, a thread first reads the visited flag, and only if it is 0 does it try to claim the vertex with an atomic compare and swap from 0 to 1. The visited flags are C++ std::atomic bytes. Only the thread that wins writes the level and the parent of the vertex and appends it to its own private buffer, so no two threads write the same place and no lock is used. When the loop ends, each thread writes its buffer size to a shared array, one thread computes an exclusive prefix sum of those sizes, and the threads copy their buffers into the next frontier at their own offsets. The next frontier then becomes the current one, and the search stops when it is empty. The kernel checks its input with the same shared check as the sequential code, and the thread count is an argument, not read from the environment. The pull kernel and the direction switch are described after the pseudocode.

Pseudocode 2. OpenMP push kernel (summary of src/push_omp.cpp)

    1. Mark the source as visited, set its level to 0 and its parent to itself,
    2.     and make the current frontier a list holding only the source.
    3. While the current frontier is not empty:
    4.     Split the current frontier across the threads with the chosen schedule and chunk size.
    5.     Each thread, for each vertex u in its share, for each neighbor w of u:
    6.         If the visited flag of w reads 0, try to change it from 0 to 1 in one atomic step.
    7.         If this thread made the change, set the level and parent of w
    8.             and append w to the private buffer of this thread.
    9.     Wait for all threads, and record the size of each private buffer.
    10.    One thread turns the sizes into offsets by an exclusive prefix sum.
    11.    Wait for all threads. Each thread copies its buffer into the next frontier at its own offset.
    12.    The next frontier becomes the current frontier, and the next one is emptied.
    13. Return the level array and the parent array.

The pull kernel (src/pull.cpp, Saleh Mubashar) works on the incoming edges stored in CSC form. The frontier is a bitmap with one bit for each vertex, held in 64 bit words. Each thread is given whole words of 64 vertices, so no two threads ever write the same word of the next bitmap, and the kernel needs no atomic operation. For each unvisited vertex in its words, a thread scans the incoming neighbors and stops at the first one that is in the frontier, then sets the level and parent of the vertex. The chunk size for the schedule is rounded up to a multiple of 64 vertices so that the chunks line up with the words.

The direction switch (src/direction_switch.cpp, Saleh Mubashar) starts in push and uses the decision function next_direction from scripts/tuning/switch_decision.h. It moves from push to pull when m_f is larger than m_u divided by alpha, and from pull back to push when n_f is smaller than n divided by beta. Equality does not switch. After each push level, the new frontier list is turned into a bitmap if the search moves to pull, and after a pull level the bitmap is turned back into a list, in parallel, with the same prefix sum over buffer sizes that push uses. The counts m_f and n_f are summed during the level, by an atomic add in push and by an OpenMP reduction in pull. The values alpha 14 and beta 24 are the defaults. In this kernel, each thread sets the OpenMP schedule for its own loops, because the schedule setting belongs to one thread, a point described in Section 4.

The independent oracle (src/oracle.cpp, Saleh Mubashar) is a plain queue BFS written separately from the sequential baseline, with a function that compares two level arrays and describes the first difference. The benchmark program (src/main.cpp) checks every run against it.

## 4. Correctness validation

Each component is checked against an independent reference wherever one exists: hand derived results, a separate Python program, or GAP. The records are kept by the group. No timing from these correctness runs is reported, and none of them ran on the benchmark machine.

The test graphs are the hand checkable 6 vertex graph (edges 0 to 1, 0 to 2, 1 to 3, 2 to 3, 3 to 4, 4 to 5, source 0, expected levels 0, 1, 1, 2, 3, 4), a random directed graph and a power law directed graph with 1000 vertices and 8000 edges each, generated with the fixed seed 20261128, and a path of 1,000,000 vertices. On the power law graph 843 vertices are reachable from vertex 0, and the others are unreachable and keep level −1.

| Component | What was checked | Result |
|---|---|---|
| Reader and CSR and CSC builder | 23 checks: expected arrays for the 6 vertex graph, CSC edge count equal to m, every CSC edge present in CSR, CSC order, 11 rejected files | All pass |
| Sequential BFS | 8 cases (6 vertex graph; random and power law graphs from sources 0, 1 and 500; the path) against a separate Python BFS: level and parent of every vertex and the visit order | 0 mismatches |
| Sequential BFS, bad input | 8 cases (7 rejected inputs and one accepted control), each with the expected result and reason | All pass |
| Sequential BFS against GAP | 7 cases, levels derived from GAP's parent array, and GAP's own verifier | 0 level mismatches |
| Sequential DFS | 8 cases against a separate iterative DFS: parents, discovery order, finish order and seven structural properties | 0 mismatches |
| Spanning tree | 24 checks: 7 trees from the BFS (edges exist, level of child is level of parent plus 1, edge count is reached minus 1) and negative tests (cycle, wrong level, wrong source parent, bad length, out of range) | All pass |
| Push kernel, small graphs | 42 configurations (7 graph and source cases, threads 1, 2 and 4, static and dynamic schedules), 10 repeats each, 420 runs | 420 of 420 pass |
| Push kernel, path of 1,000,000 vertices | 6 configurations (threads 1, 2 and 4, static and dynamic), 10 repeats each, 60 runs | 60 of 60 pass |
| Pull, switch and sequential kernels, first version | 144 combinations (6 vertex graph, random and power law graphs with 1000 vertices; sequential, push, pull and switch; threads 1, 2 and 4; static and dynamic; sources 0 and 1), each checked against the oracle | 4 of 144 failed, all in switch mode with 4 threads and the static schedule |
| Switch kernel, first version, 4 threads, static | 40 repeats on each of the three small graphs, in several batches | 8 to 12 of 40 failed on the 6 vertex graph, 16 to 21 on the random graph, 35 to 37 on the power law graph |
| Pull, switch and sequential kernels, after the fix | The same 144 combinations; 40 repeats of switch at 4 threads static on the three graphs, and 40 repeats from each of sources 1 and 500 on the two larger ones (280 runs); 144 runs on the two graphs with 100,000 vertices (push, pull and switch; threads 1, 2, 4 and 8; both schedules; sources 0, 1 and 500); 60 runs of switch at 8 threads, static, chunk 7 | 0 failures in all 628 runs |

For every push run the level array is compared with the sequential BFS for every vertex. The parent arrays are not required to equal the sequential ones, because the thread that gets to a vertex first wins, so the parent can differ from run to run. They are checked as a valid BFS tree instead: each parent edge exists, and each parent's level is one less than its child's. On the small graphs the level array was also identical across the 10 repeats of each configuration. On the path, each repeat is its own process, and each one matched the sequential levels.

The first version of the switch kernel had a fault that showed only with 4 threads and the static schedule. The call that sets the OpenMP schedule was placed inside a block that one thread runs, and the schedule setting belongs to the thread that makes the call, so the other threads used a different splitting rule in the same loop. Some vertices of the frontier were then never searched, and the oracle reported a level mismatch (for example, vertex 5 of the 6 vertex graph with level −1 where level 4 was expected). The fault was found by our check against the oracle, the fix moves the call so that every thread makes it, and the runs after the fix are in the last row of the table. The graphs used for the runs after the fix were made by the two generators with seed 20261130, and they are not the same graphs as the earlier ones (seed 20261128). All of these runs were made on the laptop used for correctness.

ThreadSanitizer was not run. Its runtime library is missing from the compiler on the laptop used for correctness, and on the Mac a build with it crashed inside the uninstrumented OpenMP library from Homebrew. The correctness evidence for the parallel kernels is therefore the result comparison above and not a race detector, and the absence of failures in the runs listed is not a proof that no race exists. The laptop has 2 cores and 4 hardware threads, so the 4 thread runs share cores. Nothing in this section was run on the Mac.

## 5. Experimental setup

All timing runs were made on Saleh Mubashar's MacBook Air with an Apple M4 chip (4 performance cores, 6 efficiency cores, 16 GB of memory, macOS 26.5.2), plugged in. The runs use 1, 2 and 4 threads. The code was built with Apple clang 17.0.0 (clang-1700.0.13.5) and Homebrew libomp 23.1.6, with -std=c++17 -O2 and the OpenMP flags for Apple clang. The timing rule is to time the kernel only, without file reading, the CSR and CSC construction or allocation, with 7 repeats for each configuration, and to report the median together with the minimum and the maximum. The chunk size is 64 for every run, the source vertex is 0, and the switch uses alpha 14 and beta 24 unless a run says otherwise. Every timed run was checked against the oracle. The laptop used for correctness has an Intel i7-6600U (2 cores, 4 threads) and MinGW GCC 15.2.0, and it is not used for any reported timing.

The graphs are two random directed graphs (scripts/gen_random.py) and two power law directed graphs (scripts/gen_powerlaw.py), each pair with 1,000 vertices and 8,000 edges and with 100,000 vertices and 1,600,000 edges, all made with seed 20261130. The vertex and edge counts are in results/graph_sizes.csv. Graphs with 1,000,000 vertices were planned in the proposal and were not run. The graphs are not stored in the repository, and the same seed gives the same file. Sequential BFS from vertex 0 reaches 997 of the 1,000 vertices of the random graph and 951 of the power law graph, and 100,000 and 98,348 vertices of the two large graphs. No bandwidth measurement is among the results. The static against dynamic schedule study uses the same programs and graphs, with the schedule as a command line option, and the threshold tuning is described in Section 6.4. No memory bandwidth measurement was made.

## 6. Results and discussion

Every number in this section was measured on the benchmark machine and is in results/mac_benchmarks.csv or results/tuning_grid.csv. Speedup is the median time of the sequential BFS divided by the median time of the kernel, and efficiency is the speedup divided by the number of threads. Each configuration has 7 repeats and one source vertex, so the minimum and maximum are given where they matter. All times are medians in milliseconds.

### 6.1 Push kernel scaling

On the graphs with 1,000 vertices the sequential BFS takes 0.0155 ms (random) and 0.0310 ms (power law), and the push kernel with 4 threads takes 0.3742 ms and 0.1743 ms. The work of one search is smaller than the cost of starting and joining the threads and of the barriers between levels, so the kernels with 2 or 4 threads are slower than the sequential one on these graphs, and push with 4 threads has a speedup of 0.04 and 0.18. We do not use them to judge scaling.

On the graphs with 100,000 vertices, the sequential BFS takes 5.1098 ms (random) and 4.5800 ms (power law). Each cell of the table gives the median time, the speedup and the efficiency, with the dynamic schedule.

| Graph | Kernel | 1 thread | 2 threads | 4 threads |
|---|---|---|---|---|
| random100k | sequential BFS | 5.1098 ms | | |
| random100k | push | 6.0795 ms, 0.84x, 0.84 | 4.0065 ms, 1.28x, 0.64 | 3.0158 ms, 1.69x, 0.42 |
| random100k | pull | 11.6808 ms, 0.44x, 0.44 | 6.6595 ms, 0.77x, 0.38 | 4.1280 ms, 1.24x, 0.31 |
| random100k | switch | 3.8703 ms, 1.32x, 1.32 | 3.3871 ms, 1.51x, 0.75 | 3.0378 ms, 1.68x, 0.42 |
| powerlaw100k | sequential BFS | 4.5800 ms | | |
| powerlaw100k | push | 5.3320 ms, 0.86x, 0.86 | 3.8203 ms, 1.20x, 0.60 | 3.1079 ms, 1.47x, 0.37 |
| powerlaw100k | pull | 6.2814 ms, 0.73x, 0.73 | 3.9897 ms, 1.15x, 0.57 | 2.7649 ms, 1.66x, 0.41 |
| powerlaw100k | switch | 3.1706 ms, 1.44x, 1.44 | 2.8066 ms, 1.63x, 0.82 | 2.6997 ms, 1.70x, 0.42 |

With one thread, push is slower than the sequential BFS (speedups of 0.84 and 0.86), which is the cost of the atomic operations, the private buffers and the prefix sum. With 4 threads push reaches a speedup of 1.69 on the random graph and 1.47 on the power law graph, an efficiency of 0.42 and 0.37. Compared with its own time on one thread, push with 4 threads is 2.02 times faster on the random graph (6.0795 ms to 3.0158 ms) and 1.72 times faster on the power law graph (5.3320 ms to 3.1079 ms). The maximum times in the data are well above the medians (for example 4.4047 ms against 3.0158 ms for push with 4 threads on the random graph), so single repeats can be much slower. A speedup below 2 on 4 threads is consistent with the paper's claim that graph kernels are limited by memory, but these runs do not measure memory traffic, so they do not show that this is the cause.

### 6.2 Pull kernel and direction switch

The pull kernel is slower than push on one thread (11.6808 ms against 6.0795 ms on the random graph, 6.2814 ms against 5.3320 ms on the power law graph), because it looks at the incoming edges of every unvisited vertex at every level. It scales better, from 11.6808 ms to 4.1280 ms on the random graph (2.83 times) and from 6.2814 ms to 2.7649 ms on the power law graph (2.27 times). With 4 threads it is faster than push on the power law graph (2.7649 ms against 3.1079 ms) and slower on the random graph (4.1280 ms against 3.0158 ms).

The switch kernel is the fastest of the three on one thread (3.8703 ms and 3.1706 ms), and it reaches a speedup of 1.68 and 1.70 with 4 threads. Most of that advantage over the sequential BFS is not due to the threads. On one thread the switch already has a speedup of 1.32 and 1.44, because it uses the pull step for the large middle levels, and its time falls by only 1.27 times (random) and 1.17 times (power law) from 1 to 4 threads. For the search from vertex 0 with alpha 14 and beta 24, the switch used push for 5 levels and pull for 2 on the random graph, and push for 4 levels and pull for 2 on the power law graph. On the random graph the switch with 4 threads (3.0378 ms) is not faster than push with 4 threads (3.0158 ms), a difference of 0.7 percent that is far smaller than the spread between repeats. On the power law graph the switch (2.6997 ms) is 2.4 percent faster than pull (2.7649 ms) and 13 percent faster than push (3.1079 ms).

### 6.3 Static against dynamic scheduling

The table compares the two schedules with 4 threads, with the minimum and maximum of the 7 repeats.

| Graph | Kernel | Static, median (min to max) | Dynamic, median (min to max) |
|---|---|---|---|
| random100k | push | 3.0550 (2.9658 to 4.5295) | 3.0158 (3.0025 to 4.4047) |
| random100k | pull | 3.9487 (3.9265 to 5.0019) | 4.1280 (4.0777 to 5.2395) |
| random100k | switch | 3.0289 (3.0104 to 4.4855) | 3.0378 (3.0036 to 4.4413) |
| powerlaw100k | push | 3.4251 (2.9048 to 4.1994) | 3.1079 (2.9616 to 4.4992) |
| powerlaw100k | pull | 2.5942 (2.5691 to 3.8055) | 2.7649 (2.7427 to 4.0185) |
| powerlaw100k | switch | 2.6751 (2.6578 to 3.6614) | 2.6997 (2.5885 to 3.8121) |

Neither schedule is better in every row. Dynamic is faster for push on the power law graph (3.1079 ms against 3.4251 ms, 9 percent), static is faster for pull on both graphs (6 percent on the power law graph, 4 percent on the random graph), and for the switch the two medians differ by less than 1 percent. In every row the ranges of the two schedules overlap, and the study uses one source vertex and 7 repeats, so we cannot say that either schedule is better for these graphs. The power law graphs have a few vertices of very high degree, which is where dynamic scheduling is expected to help, and this study does not show a clear effect of that kind.

### 6.4 Switch thresholds

The tuning follows docs/tuning_plan.md. All 40 pairs of alpha in 8, 10, 12, 14, 15, 18, 20, 24 and beta in 12, 18, 24, 32, 48 were run with the switch kernel on the two graphs with 1,000 vertices, with 4 threads, the dynamic schedule and 7 repeats, from sources 0, 1 and 500. The table gives the mean over the three sources of the median time.

| Graph | Lowest mean median (alpha, beta) | Second | Third | alpha 14, beta 24 | alpha 15, beta 18 | Highest in grid |
|---|---|---|---|---|---|---|
| powerlaw1000 | (15, 32): 0.3037 ms | (15, 48): 0.3055 ms | (8, 18): 0.3141 ms | 0.4809 ms | 0.3198 ms | (12, 24): 0.5705 ms |
| random1000 | (18, 48): 0.3047 ms | (20, 48): 0.3096 ms | (14, 48): 0.3108 ms | 0.3163 ms | 0.3888 ms | (15, 32): 0.4046 ms |

On the power law graph, the pair of the paper (14, 24) is 58 percent slower than the lowest pair in the grid, and on the random graph it is 4 percent slower than the lowest pair. The pair of GAP (15, 18) is close to the lowest pair on the power law graph and 28 percent slower on the random graph. The best pair is not the same on the two graphs. The measurement is also noisy: for the pair (14, 24) on the power law graph, the median time is 0.3089 ms from source 500, 0.5428 ms from source 0 and 0.5911 ms from source 1, a spread as large as the gap between pairs. These graphs are small, and the search on them is dominated by thread start and barrier costs (Section 6.1), so the grid shows how the switch behaves on small graphs and may not carry over to graphs with 100,000 vertices or more. The rule in docs/tuning_plan.md picks the pair with the lowest median time on the power law graph and uses (14, 24) only to break a tie. The gap above is not a tie under that rule, so we report alpha 15 and beta 32 (0.3037 ms) as the winner of this grid, and not the pair of the paper. This is the winner on one power law graph with 1,000 vertices, three source vertices and 7 repeats, under the noise described above, and it is not shown to be the best pair for other graphs or for larger ones. On the random graph the winner would be (18, 48). The tuning was not repeated on the graphs with 100,000 vertices, and the speedups in Section 6.2 were measured with alpha 14 and beta 24, not with the winner.

## 7. Conclusion and references

### Conclusion

The group has a graph reader, a CSR and CSC builder, a sequential queue based BFS, a sequential DFS, a BFS spanning tree, an OpenMP push kernel, an OpenMP pull kernel with a bitmap frontier, a direction switch, an independent oracle, two graph generators and a timing program. Each part was checked against independent results as described in Section 4. The check of the first version of the switch kernel found a fault that appeared with 4 threads and the static schedule, and no failure remained in the 628 runs made after the fix. On graphs with 100,000 vertices and 4 threads, the best of the parallel kernels reached a speedup of about 1.7 over the sequential BFS, an efficiency of about 0.4. Most of the switch kernel's advantage is already present on one thread, so it comes from the change of direction and not from the threads. On graphs with 1,000 vertices, thread start and barrier costs outweigh the work, and the kernels with 2 or 4 threads are slower than the sequential one. The paper's claim that graph kernels are memory bound is consistent with a speedup below 2 on 4 threads, but these runs did not measure memory traffic and do not test the claim. The grid of 40 pairs on the graphs with 1,000 vertices gives alpha 15 and beta 32 as the winner under our rule, with high variance, and it was not repeated on the large graphs (Section 6.4). Graphs with 1,000,000 vertices, a bandwidth measurement, ThreadSanitizer and connected components were not done.

### References

Kepner, J., Bader, D., Buluç, A., Gilbert, J., Mattson, T., and Meyerhenke, H. (2015). Graphs, Matrices, and the GraphBLAS: Seven Good Reasons. Procedia Computer Science, 51, 2453 to 2462. https://doi.org/10.1016/j.procs.2015.05.353

Beamer, S., Asanović, K., and Patterson, D. (2012). Direction-optimizing breadth-first search. In 2012 International Conference for High Performance Computing, Networking, Storage and Analysis (pp. 1 to 10). https://doi.org/10.1109/SC.2012.50

Yang, C., Buluç, A., and Owens, J. D. (2018). Implementing Push-Pull Efficiently in GraphBLAS. In Proceedings of the 47th International Conference on Parallel Processing (pp. 1 to 11). https://doi.org/10.1145/3225058.3225122

Project repository. https://github.com/rauf17/parallel-bfs-spmv (public).

GAP Benchmark Suite. https://github.com/sbeamer/gapbs, commit 941462c7c42e786e4e006a9211b0576ef78d23f7. Used as a cross check and a reference only, built unchanged outside our source folder. Its LICENSE file gives a copyright line for the Regents of the University of California and three numbered conditions, and it does not name a licence. The source headers point to a file named LICENSE.txt, which does not exist (see docs/research/01_baseline_survey.md and docs/research/03_bfs_baseline_check.md).

LAGraph. https://github.com/GraphBLAS/LAGraph, commit 7543de1f310371c540c23ff5da82705aa4e94ea0. Its LICENSE file says BSD, lists two numbered conditions and gives no version. Its source headers carry the line SPDX-License-Identifier: BSD-2-Clause (see docs/research/01_baseline_survey.md). Reference only, no code used.

SuiteSparse:GraphBLAS. https://github.com/DrTimothyAldenDavis/GraphBLAS. Apache License 2.0. Named as related work, not used.

### AI use disclosure

AI use disclosure: We used two AI tools, Claude (Anthropic) and Gemini (Google). We used them to plan the work and divide it between us, to find and read background material, to draft and edit the text of the proposal and of this report, to help write and debug C++17 and OpenMP code and the Python graph generators and benchmark scripts, to discuss and summarize benchmark outputs, and to check drafts against the paper. The group designed the project, chose the algorithms and the experiments, ran every program, and made the decisions reported here, such as the baseline, the thresholds and what to claim. All code was compiled and tested by us, and the parallel kernels were checked against independent references (an oracle, a separate Python BFS and the GAP benchmark suite), and this checking found and removed a fault in the first version of the switch kernel (Section 4). The timing results come only from our own runs on the benchmark machine. Not every prompt was saved word for word, because some exploratory sessions were not kept, so we do not claim a complete prompt log, and we can show representative prompts and the records of our checks on request. We have read and reviewed everything in this report and in the repository, and we are responsible for every line of code and every claim in them, and we can explain them.
