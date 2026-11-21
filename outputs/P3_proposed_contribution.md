# 3. Proposed Contribution

All page numbers in this section are PDF page numbers of the paper (p. 1 to p. 10).

## 3.1 Contribution

The matrix view of BFS is the paper's idea. The paper shows that one BFS step is a sparse matrix vector product with user definable addition and multiplication (p. 3, p. 4), and it argues that graph kernels are limited by memory bandwidth rather than arithmetic (p. 7). It does not give a shared memory parallel BFS kernel of its own. Switching between push and pull at each level is prior work: direction optimizing BFS by Beamer et al. (2012, TO VERIFY), later studied in a GraphBLAS setting by Yang, Buluç and Owens (TO VERIFY). We claim neither idea, and we do not claim the paper is wrong. Our contribution has three parts. First, an OpenMP design of the push kernel, the pull kernel and the switch between them on CSR and CSC arrays. Second, a study of static against dynamic OpenMP scheduling on graphs with skewed degrees. Third, tuning of the switch thresholds on our own graphs, with the results explained by edges examined, atomic operations and memory traffic. A plain sequential BFS expands one vertex at a time on one core, so all three parts are new relative to it.

## 3.2 Course Concepts and Our Design Choices

Decomposition (course concept). We use vertex based decomposition. In push, the frontier list is divided among threads, and each thread expands the outgoing edges of its vertices. In pull, the unvisited vertices are divided among threads, and each thread scans incoming edges. Our design choice is to keep vertex decomposition in both directions. Edge based decomposition, which would split the edges of a single hub across threads, is outside our scope, and we will report where its absence limits speedup.

Work distribution (course concept). OpenMP offers static scheduling, which gives each thread an equal block of loop iterations in advance, and dynamic scheduling, which hands out chunks of iterations as threads become free. On a skewed graph, equal numbers of vertices can carry very unequal numbers of edges, so static scheduling may leave threads idle, while dynamic scheduling adds overhead for every chunk. The comparison of the two, and the choice of chunk size, is our design study.

Synchronization (course concept). In push, two threads may discover the same vertex in the same level. An atomic test and set on the visited array lets exactly one of them claim it. Our design choice is to read the visited entry first and attempt the atomic operation only if the vertex looks unvisited, which avoids most atomic operations on vertices that are already claimed. Pull needs no atomics, because each thread writes only the level and visited entries of the vertices it owns. The only synchronization in pull is the barrier at the end of each level.

Reductions and per thread buffers (course concept and design choice). Each push thread writes newly found vertices into its own private buffer, so threads never write to a shared list during the level. At the end of the level, each thread's count goes through a prefix sum, a running total that gives each thread its starting offset, and the buffers are copied into one shared next frontier. That merge scheme is our design choice. The switch rule needs the number of frontier vertices and the number of edges they hold, and we compute these with OpenMP reduction clauses, which are a course concept.

## 3.3 The Direction Switch Rule

We test the standard heuristic from direction optimizing BFS (Beamer et al., 2012, TO VERIFY). Let m_f be the number of outgoing edges of the current frontier, m_u the number of incoming edges of all unvisited vertices, n_f the number of frontier vertices, and n the number of vertices. The search starts in push. It switches from push to pull when m_f > m_u / α, which means the frontier would check more edges than a pull pass over the unvisited vertices, scaled by α. It switches back from pull to push when n_f < n / β, which means the frontier has become small again. The values α = 14 and β = 24 are reported in the BFS literature (TO VERIFY). We start from them and tune both constants on our own random and power law graphs. The tuned values are a property of our graphs and machine, not a general result.

## 3.4 Risks

| Risk | Mitigation |
|---|---|
| Pull is slower than push on sparse random graphs with low degree | Keep push only as a measured option; the switch should then rarely choose pull, and we report that as a result |
| Atomic operations dominate push time on hub vertices | Read visited before the atomic attempt, count atomic attempts per level, and compare with pull, which uses none |
| Memory traffic keeps speedup below 2 | Measure memory bandwidth and machine balance on the Mac, report efficiency honestly, and explain the result with edges examined per second |
| OpenMP setup on macOS, since Apple's default clang has no OpenMP | Record the exact compiler and libomp setup; keep the laptop build for correctness checks while the Mac setup is fixed |
| Kernels run for only milliseconds, so timing is noisy | Time the kernel only, take the median of at least 5 runs, and use the largest graphs that fit in memory |
| Threads placed on efficiency cores distort scaling | Record the Mac's performance core count once known, and keep thread counts within it for the main results |

## 3.5 Work Division

Final timings are measured on Saleh Mubashar's Mac, and Abdul Rauf's laptop is used for debugging and correctness only. The Mac's core count is not given here until it is recorded. All timing runs take place on Saleh Mubashar's Mac, and the owner of each experiment designs its run script and analyzes its results. Implementation and experiment tasks are split equally, three implementation tasks and two experiments per member, and every task below is planned except the report sections already drafted.

| Area | Drafted by | Must be able to explain |
|---|---|---|
| Implementation: Edge list reader and CSR/CSC builder | Abdul Rauf (planned) | Both members |
| Implementation: Queue BFS oracle and level array checker | Saleh Mubashar (planned) | Both members |
| Implementation: Sequential push baseline as Boolean SpMV | Abdul Rauf (planned) | Both members |
| Implementation: OpenMP pull kernel with frontier bitmap | Saleh Mubashar (planned) | Both members |
| Implementation: OpenMP push kernel with per thread buffers and atomics | Abdul Rauf (planned) | Both members |
| Implementation: Direction switch with reductions for m_f, m_u and n_f | Saleh Mubashar (planned) | Both members |
| Experiments: Correctness tests on the 6 vertex and random graphs | Abdul Rauf (planned) | Both members |
| Experiments: Timing harness, bandwidth and machine balance on the Mac | Saleh Mubashar (planned) | Both members |
| Experiments: Switch threshold tuning for alpha and beta | Abdul Rauf (planned) | Both members |
| Experiments: Static vs dynamic schedule and chunk size study | Saleh Mubashar (planned) | Both members |
| Report: Sections 1 to 4 (Sections 1 to 3 drafted; Section 4 planned, with Saleh Mubashar's pseudocode for the pull kernel and the switch) | Abdul Rauf | Both members |
| Report: Sections 5 and 6 (planned) | Saleh Mubashar | Both members |

Both members must be able to explain every section of this proposal at the defense.

## 3.6 What a Negative Result Would Teach Us

A negative result is still informative. If dynamic scheduling does not beat static scheduling, the counters show whether the cause is scheduling overhead or a single hub that no schedule can split. If the switch brings no gain on a graph, the edge counts show that push already examined few extra edges there. If speedup stays below 2, the measured bandwidth and machine balance show whether memory traffic is the limit, which tests the paper's memory bound argument (p. 7) on a shared memory machine. In each case we can explain where the time goes. The course guide does not penalize a project simply because speedup is modest or negative on small graphs, and marks depend on valid measurement and explanation (guide, Section 10).
