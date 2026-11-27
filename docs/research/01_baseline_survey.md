Research record. Not project code. Source repositories are cited by URL and commit hash, and their code is not included in this repository.

# Baseline survey: GAP Benchmark Suite and LAGraph

Written 28 November 2026 from local shallow clones. Nothing was copied into src/, data/, scripts/ or docs/. Every claim below cites a file path and a commit hash. Anything not checked is marked "not verified".

Commits used:

| Repo | URL | Commit | Commit date |
|---|---|---|---|
| GAP Benchmark Suite | https://github.com/sbeamer/gapbs | `941462c7c42e786e4e006a9211b0576ef78d23f7` | 2026-10-13 |
| LAGraph | https://github.com/GraphBLAS/LAGraph | `7543de1f310371c540c23ff5da82705aa4e94ea0` | 2026-07-21 |

Paths below are relative to each clone, which sit in private-notes/verify/baselines/gapbs and private-notes/verify/baselines/LAGraph.

---

## 1. Beamer code (GAP Benchmark Suite)

**Repo and commit:** https://github.com/sbeamer/gapbs at `941462c7c42e786e4e006a9211b0576ef78d23f7`.

**Licence:** file `LICENSE` (the file is named `LICENSE`, although the source headers say "See LICENSE.txt", which does not exist). The copyright line is "Copyright (c) 2015, The Regents of the University of California (Regents). All Rights Reserved." The file does not name the licence. Its text has three numbered conditions (keep the copyright notice, reproduce it in binaries, no use of the Regents name for endorsement) and an "AS IS" disclaimer, which is the standard 3 clause BSD text. The name "3 clause BSD" is my reading of the text, not a label in the file.

**Direction optimizing BFS:** `src/bfs.cc` at commit `941462c`. It has no separate header for BFS. It includes `bitmap.h`, `sliding_queue.h`, `pvector.h` and `platform_atomics.h` from `src/`.

| Part | Lines in `src/bfs.cc` | What it does |
|---|---|---|
| Push step (called TDStep, top down) | 67 to 89 | Threads share the frontier queue (a SlidingQueue). Each thread uses a private QueueBuffer. For each out neighbor v it reads the parent entry of v, and if that entry is still negative (unvisited) it tries to claim v with an atomic `compare_and_swap` (line 79). The winner pushes v into its buffer and adds the degree to `scout_count`. |
| Pull step (called BUStep, bottom up) | 46 to 64 | A parallel loop over all vertices with a sum reduction of the count of newly found vertices (`awake_count`) and dynamic scheduling in chunks of 1024 (line 50). Each unvisited vertex scans its list of in neighbors and stops at the first neighbor in the frontier bitmap (lines 53 to 59). No atomic operation is used. |
| Queue to bitmap | 92 to 98 | Uses `set_bit_atomic`. |
| Bitmap to queue | 100 to 112 | Thread local buffers, then `slide_window`. |
| Switch, push to pull | 143 | Line 143 tests whether the number of edges out of the new frontier (`scout_count`) is larger than the edges left to check divided by alpha. |
| Switch, pull to push | 158 to 159 | Lines 158 and 159 make the pull loop repeat while either the count of newly found vertices is at least as large as in the previous pull level, or that count is larger than the vertex count divided by beta. |
| Edges left bookkeeping | 140, 166 | `edges_to_check` starts at the total directed edge count and shrinks by `scout_count` on each push level. |
| Output | 114 to 120, 174 to 178 | The function returns a parent array. Unvisited vertices hold the negative of their out degree during the search, and unreachable vertices end as -1. |

**Alpha and beta in the code:** `src/bfs.cc` line 122 to 123, the default arguments of `DOBFS`, which set the two switch constants alpha and beta to 15 and 18. The caller at line 258 calls `DOBFS` with the graph, the next source vertex and the logging flag only, so the defaults are used. A search of the other files in `src/` found no mention of alpha or beta. Inside `src/bfs.cc` they appear only in the comment at line 26, the default arguments at line 123, and the tests at lines 143 and 159.

**Comparison with our proposal:** our proposal uses alpha = 14 and beta = 24, taken from Beamer, Asanović and Patterson (2012). Our own check of that paper is recorded in `private-notes/verify/citations.md` (rule on PDF page 4, values on PDF page 5). **The GAP code differs: alpha = 15 and beta = 18, not 14 and 24.** I did not change any project file. The two sets of values are both legitimate to cite, but they must not be mixed up. If we say "Beamer's code", the values are 15 and 18. If we say "Beamer et al. (2012)", the values are 14 and 24. The comment at `src/bfs.cc` lines 37 to 40 cites the 2012 paper as the source of the method, and the source gives no reason for the different defaults (not verified, since no comment explains them).

**Other differences from our design (all from `src/bfs.cc`, commit `941462c`):**
- The switch test compares `scout_count` (edges out of the new frontier) with `edges_to_check` divided by alpha. Our proposal uses m_f > m_u / alpha, with m_u the incoming edges of unvisited vertices. GAP's `edges_to_check` is an estimate that starts at the total edge count and only shrinks by the frontier's edges on push levels, so it is not the same quantity as our m_u.
- The return to push is not a simple "n_f < n / beta". GAP keeps pulling while the count of newly found vertices is still growing or is above n / beta (line 158 to 159).
- GAP stores a parent array, not a level array. Our oracle checks levels.
- GAP's pull already uses dynamic scheduling with chunks of 1024 (line 50), which matters for our static against dynamic study. This is a finding, and it affects how we describe our own contribution.

**Build check on Windows:** MinGW GCC 15.2.0 and GNU Make 4.4.1 are already installed (`g++.exe x86_64-posix-seh-rev0`, `mingw32-make`). `mingw32-make -n bfs` prints `g++ -std=c++11 -O3 -Wall -fopenmp src/bfs.cc -o bfs` (from `Makefile`). I compiled that exact command from PowerShell with the MinGW `bin` directory (installed outside the repository) first on PATH, writing the executable outside the repo. It built with no warnings and produced a 189,672 byte executable. `bfs -g 14 -k 16 -n 3 -v` (Kronecker graph, 16,381 nodes) reported "Verification: PASS" on all trials, and `bfs -u 14 -k 16 -n 2 -v` with OMP_NUM_THREADS=2 (uniform random graph) also passed. These runs are a smoke test for building only. They are not measurements and must not be used as results. The `g++` found first on the Git Bash PATH failed silently on a trivial program (exit 1, no message), so builds must be run from PowerShell or with the MinGW directory first on PATH. Nothing was installed. I did not build for macOS.

Not verified: GAP behavior on a directed input graph (I only ran its generated graphs, which it reports as undirected), and any run with the 6 vertex graph `data/graph6.txt` (its input reader was not tested).

---

## 2. LAGraph

**Repo and commit:** https://github.com/GraphBLAS/LAGraph at `7543de1f310371c540c23ff5da82705aa4e94ea0`.

**Licence:** file `LICENSE`. Its text says "BSD" (no version number), with two numbered redistribution conditions, an acknowledgments and disclaimers paragraph and a "NO WARRANTY" paragraph. Copyright line: "Copyright 2019-2022 LAGraph Contributors. All Rights Reserved." Source headers, for example `src/algorithm/LAGr_BreadthFirstSearch.c`, carry an SPDX tag naming BSD-2-Clause. So the licence is BSD, and the headers say the 2 clause version.

**Algorithms in `src/algorithm/` (the main set):**
`LAGr_Betweenness.c`, `LAGr_BreadthFirstSearch.c`, `LAGr_ConnectedComponents.c`, `LAGr_PageRank.c`, `LAGr_PageRankGAP.c`, `LAGr_SingleSourceShortestPath.c`, `LAGr_TriangleCount.c`, `LAGraph_TriangleCount.c`, `LG_BreadthFirstSearch_SSGrB.c`, `LG_BreadthFirstSearch_vanilla.c`, `LG_CC_Boruvka.c`, `LG_CC_FastSV6.c`, `LG_CC_FastSV7.c`. The folder `src/algorithm/template/` holds shared code.

**Algorithms in `experimental/algorithm/` (less stable):**
`LAGr_BreadthFirstSearch_Extended.c`, `LAGr_EdgeBetweennessCentrality.c`, `LAGr_MarkovClustering.c`, `LAGr_MaxFlow.c`, `LAGr_MaximumMatching.c`, `LAGr_Modularity.c`, `LAGr_PageRankGX.c`, `LAGr_PartitionQuality.c`, `LAGr_PeerPressureClustering.c`, `LAGr_SwapEdges.c`, `LAGr_TriangleCount_GPU.c`, `LAGraph_AllKCore.c`, `LAGraph_AllKTruss.c`, `LAGraph_BF_basic.c`, `LAGraph_BF_basic_mxv.c`, `LAGraph_BF_basic_pushpull.c`, `LAGraph_BF_full.c`, `LAGraph_BF_full1.c`, `LAGraph_BF_full1a.c`, `LAGraph_BF_full2.c`, `LAGraph_BF_full_mxv.c`, `LAGraph_BF_pure_c.c`, `LAGraph_BF_pure_c_double.c`, `LAGraph_CFL_reachability.c`, `LAGraph_Coarsen_Matching.c`, `LAGraph_EstimateDiameter.c`, `LAGraph_ExactDiameter.c`, `LAGraph_FastGraphletTransform.c`, `LAGraph_HITS.c`, `LAGraph_Hdip_Fiedler.c`, `LAGraph_HelloWorld.c`, `LAGraph_KCore.c`, `LAGraph_KCoreDecompose.c`, `LAGraph_KTruss.c`, `LAGraph_MaximalIndependentSet.c`, `LAGraph_MaximalMatching.c`, `LAGraph_MultiSourceBFS.c`, `LAGraph_RegularPathQuery.c`, `LAGraph_RichClubCoefficient.c`, `LAGraph_SquareClustering.c`, `LAGraph_SwapEdges.c`, `LAGraph_VertexCentrality_Triangle.c`, `LAGraph_argminmax.c`, `LAGraph_cc_lacc.c`, `LAGraph_cdlp.c`, `LAGraph_cdlp_withsort.c`, `LAGraph_coloring_MIS.c`, `LAGraph_coloring_independent_set.c`, `LAGraph_dnn.c`, `LAGraph_lcc.c`, `LAGraph_msf.c`, `LAGraph_scc.c`, `LG_BreadthFirstSearch_SSGrB_Extended.c`, `LG_BreadthFirstSearch_vanilla_Extended.c`, `LG_CC_FastSV5.c`, `LG_CC_FastSV7_FA.c`.

**Candidate algorithms** (all paths relative to the LAGraph clone, commit `7543de1`):

| Candidate | In LAGraph? | File path | Sequential or parallel, push or pull |
|---|---|---|---|
| BFS | Yes | `src/algorithm/LAGr_BreadthFirstSearch.c` (dispatch), `src/algorithm/LG_BreadthFirstSearch_SSGrB.c` and `src/algorithm/template/LG_BreadthFirstSearch_SSGrB_template.c` (push and pull), `src/algorithm/LG_BreadthFirstSearch_vanilla.c` (push only) | With SuiteSparse:GraphBLAS it uses push and pull. Without it, push only. The files contain no OpenMP pragma lines (0 matches in the SSGrB file and its template), so any parallelism comes from the GraphBLAS library underneath, which I did not check (not verified). |
| DFS | No | none | No DFS implementation exists in the tree. See section 4. |
| Spanning tree | Partly: a minimum spanning forest, not a BFS tree | `experimental/algorithm/LAGraph_msf.c` (lines 20 to 22 say it is based on Boruvka's minimum spanning forest algorithm) | Experimental. It has no OpenMP pragma lines (0 matches), so any parallelism comes from the GraphBLAS library (not verified). Not push or pull. It is a weighted forest algorithm and outside our scope. |
| Connected components | Yes | `src/algorithm/LAGr_ConnectedComponents.c` (dispatch: `LG_CC_FastSV7` or `LG_CC_FastSV6` with SuiteSparse, `LG_CC_Boruvka` otherwise), `src/algorithm/LG_CC_FastSV6.c`, `src/algorithm/LG_CC_Boruvka.c`; also `experimental/algorithm/LAGraph_cc_lacc.c` | `LG_CC_FastSV6.c` has 4 OpenMP pragma lines, so it has its own OpenMP code. `LG_CC_Boruvka.c` has none. Neither is push or pull, because connected components is not a frontier traversal. |
| Shortest paths | Yes | `src/algorithm/LAGr_SingleSourceShortestPath.c` (delta stepping, weighted); also `experimental/algorithm/LAGraph_BF_*.c` (Bellman Ford, including `LAGraph_BF_basic_pushpull.c`) | No OpenMP pragma lines in `LAGr_SingleSourceShortestPath.c` (0 matches). Weighted, so outside our scope. |

**LAGraph's own switch values (a third set).** `src/algorithm/template/LG_BreadthFirstSearch_SSGrB_template.c`, lines 184 to 186 set alpha to 8.0, beta1 to 8.0 and beta2 to 512.0. The push to pull test at lines 276 to 277 requires that the frontier is growing and that the edges in the frontier exceed the unexplored edges divided by alpha. The pull to push test at line 289 requires that the frontier is shrinking and that its size is at most the vertex count divided by beta2. Push uses the GraphBLAS vector times matrix call `GrB_vxm` (line 307), and pull uses the matrix times vector call `GrB_mxv` with the transposed matrix (line 313). The header comment at lines 26 to 29 of `src/algorithm/LG_BreadthFirstSearch_SSGrB.c` cites Yang, Buluç and Owens (2018) and the GAP paper. So three sources use three sets of values: Beamer 2012 paper (14, 24), GAP code (15, 18) and LAGraph (8, 8 and 512).

---

## 3. Spanning tree

- Neither repository has a spanning tree algorithm that is a BFS spanning tree. A search of `gapbs/src` and `gapbs/README.md` for "spanning", "depth first" and "dfs" found no matches at commit `941462c`. In LAGraph the only spanning tree code is the minimum spanning forest in `experimental/algorithm/LAGraph_msf.c` and a mention in `src/algorithm/LG_CC_Boruvka.c` (line 22) that its method is based on Boruvka's minimum spanning forest algorithm.
- A BFS spanning tree can be read from the BFS parent array. In GAP, the parent array is produced by `DOBFS` in `src/bfs.cc` (declared at line 122, parent initialized at lines 114 to 120, returned at line 178), with the source set as its own parent at line 132 and unreachable vertices set to -1 at lines 174 to 177. The edge from the parent of v to v, taken for each reached vertex v, forms a tree over the vertices reachable from the source. In LAGraph, `LAGr_BreadthFirstSearch` returns a parent vector (`src/algorithm/LAGr_BreadthFirstSearch.c`, an optional output argument named `parent`), filled at lines 331 to 336 of the template file.
- This is a tree over the reachable part only, from one source, not a forest. It is a derived output of BFS, not a separate algorithm in either repository. GAP's own verifier `BFSVerifier` (`src/bfs.cc`, starting at line 201) already checks the properties of this tree (the source is its own parent, an edge exists from each parent to its child, and the depth difference is 1).

## 4. DFS

- A GraphBLAS version of DFS does not exist in the LAGraph tree at commit `7543de1`. A search of `src/`, `include/` and `experimental/algorithm` for "depth first", "dfs" and "cs_dfs" found DFS only in `experimental/README.txt` line 54, in a FUTURE list that names the outside packages CSparse and CXSparse for sequential depth first search and other tasks. That is a plan to add an interface to an outside package, not an implementation. `experimental/algorithm/LAGraph_scc.c` does not use DFS (it is based on the min label algorithm of Yan et al., as its header comment says).
- GAP has no DFS either (see section 3).
- DFS is sequential in the usual formulation, because each step depends on the last vertex visited, and it is not a natural sparse matrix vector product. This statement is my own reasoning, not a claim from a source file. No file in either repository implements it, so DFS cannot be cited to a real source file here.

## 5. Recommendation

Use only algorithms that exist in a source file:

1. **BFS** (our core algorithm). GAP: `src/bfs.cc`, the direction optimizing code, commit `941462c`. LAGraph: `src/algorithm/LAGr_BreadthFirstSearch.c`, commit `7543de1`, as a GraphBLAS matrix version for comparison. Reason: it is our project, and both repositories give a real, verified baseline. The GAP version builds on our Windows laptop.
2. **BFS spanning tree**, read from the BFS parent array of the same code. Reason: it is a genuine second output, it is checkable by GAP's `BFSVerifier` in `src/bfs.cc`, and no extra code is needed. Limit: neither repo has it as a separate file, so it cites to the parent array in `src/bfs.cc` lines 114 to 178, and Sir must decide whether a derived output counts as a third algorithm (see question 3).
3. **Connected components.** GAP: `src/cc.cc` (Afforest, per its header comment) and `src/cc_sv.cc`. LAGraph: `src/algorithm/LAGr_ConnectedComponents.c`. Reason: it exists in both, it is a different kernel from BFS, and it uses symmetric (undirected) input, which is a change from our directed graphs that Sir should agree to.

**Cannot be cited to a real source file:**
- **DFS.** Neither repository contains it. I do not recommend it.
- **A spanning tree as its own algorithm.** Only the minimum spanning forest (`experimental/algorithm/LAGraph_msf.c`) exists, and it is weighted and experimental. Not recommended unless Sir wants a weighted algorithm.

Shortest paths exists in both (`src/sssp.cc` in GAP, `src/algorithm/LAGr_SingleSourceShortestPath.c` in LAGraph) but needs weights, which our scope excludes, so it is a possible swap only if Sir allows weighted graphs.

Effect on our project (not verified against the course guide): our proposal says the baseline is our own sequential code and that we do not reuse third party source. Using GAP as the baseline contradicts that text, and its alpha and beta (15 and 18) differ from the 14 and 24 in our proposal and slides. Those files were not changed.

## 6. Open questions for Sir

1. Should the baseline be Beamer's GAP code at `src/bfs.cc`, run as is, with our own code added on top in separate files?
2. Is it acceptable that GAP's built in switch values are alpha = 15 and beta = 18 while Beamer's 2012 paper gives 14 and 24, and that we report both?
3. Does a BFS spanning tree read from the parent array count as one of the three algorithms?
4. Is DFS acceptable if it has no GraphBLAS or GAP source file and we write it ourselves?
5. Is connected components an acceptable third algorithm?
6. Must connected components run on symmetric (undirected) graphs, given that LAGraph requires the graph's `is_symmetric_structure` flag to be known?
7. Is minimum spanning forest from `experimental/algorithm/LAGraph_msf.c` acceptable in place of a BFS spanning tree?
8. May we add weighted shortest paths as an algorithm even though our scope excluded weighted graphs?
9. May we cite both repositories (BSD licensed) and keep our changes in our own files without copying their code into our source folders?
10. Is the final timing machine still the Mac, so that GAP and LAGraph must build there, which I could not check from this laptop?
