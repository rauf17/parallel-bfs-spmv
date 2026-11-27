Research record. Not project code. Source repositories are cited by URL and commit hash, and their code is not included in this repository.

# Baseline plan for Abdul Rauf: BFS, DFS and spanning tree

Written 28 November 2026. Reference only: no code was written, and nothing was copied into src/, data/, scripts/ or docs/. Connected components, pull, the direction switch, the timing harness and the Mac runs belong to Saleh Mubashar and are not covered here.

Commits checked with `git -C <path> rev-parse HEAD`, both matching the expected hashes:

| Repo | Local path | Commit |
|---|---|---|
| GAP Benchmark Suite | private-notes/verify/baselines/gapbs | `941462c7c42e786e4e006a9211b0576ef78d23f7` |
| LAGraph | private-notes/verify/baselines/LAGraph | `7543de1f310371c540c23ff5da82705aa4e94ea0` |

---

## 1. BFS

**File and function:** `src/bfs.cc` in gapbs at `941462c`. The function is `DOBFS`, declared at line 122. It takes the graph, a source vertex, a logging flag and the two switch constants alpha and beta (defaulting to 15 and 18), and it returns the parent array. It is called from `main` at line 258.

**Line ranges (for reference only):**

| Part | Lines in `src/bfs.cc` |
|---|---|
| Pull step, `BUStep` | 46 to 64 (parallel loop at 50 to 61, scan of the in neighbor list of u at 53, first parent found at 54 to 59) |
| Push step, `TDStep` | 67 to 89 (loop at 74 to 85, `compare_and_swap` at 79) |
| Queue to bitmap | 92 to 98 |
| Bitmap to queue | 100 to 112 |
| Parent array setup, `InitParent` | 114 to 120 |
| Alpha and beta defaults | 123 (the default values of the two switch constants, alpha 15 and beta 18) |
| Push to pull test | 143 (tests whether the edges out of the new frontier exceed the edges left to check divided by alpha) |
| Pull loop and return to push test | 150 to 159 (the pull loop repeats while the count of newly found vertices is at least the previous count, or is larger than the vertex count divided by beta; the test is on lines 158 and 159) |
| Final cleanup of the parent array | 174 to 177 |
| Verifier, `BFSVerifier` | 201 to 247 |

**Alpha and beta in this code are 15 and 18.** Our proposal uses 14 and 24 from Beamer, Asanović and Patterson (2012). I did not change any project file.

**Licence:** file `LICENSE` at `941462c`. Copyright line: "Copyright (c) 2015, The Regents of the University of California (Regents). All Rights Reserved." The file does not name the licence. Its text has three numbered conditions and an "AS IS" disclaimer, which is the standard 3 clause BSD text; that name is my reading, not a label in the file. The source header in `src/bfs.cc` line 2 says "See LICENSE.txt", but the file is called `LICENSE`.

## 2. DFS

**Source found: none found in source.**

Method: case insensitive search for `dfs` and for `depth` followed by `first`, over `src/`, `test/`, `experimental/` and `include/` (C, C++, header, makefile and cmake files), in both repos, comments included.

- **gapbs at `941462c`:** no match for "dfs" or "depth first". The word "depth" appears in four files and every use is a BFS level: `src/bc.cc` (33 lines, BFS depths for betweenness), `src/bfs.cc` (10 lines, the verifier's `depth` array at lines 198 to 220), `src/cc.cc` line 58 (a comment about the depth of a component tree), and `src/generator.h` line 134 (a loop counter for the Kronecker generator). No standard stack container is used anywhere in `src/`.
- **LAGraph at `7543de1`:** no match for "dfs" or "depth first" in source. "Depth" appears only in `src/algorithm/LAGr_Betweenness.c` (9 lines), `experimental/algorithm/LAGr_EdgeBetweennessCentrality.c` (17 lines) and `experimental/test/LG_check_edgeBetweennessCentrality.c` (8 lines), all as BFS depth. The only other mention of depth first search in the whole tree is the text file `experimental/README.txt` line 54, in a FUTURE list that names the outside packages CSparse and CXSparse for sequential depth first search and other tasks, which is a plan to link an outside package and not an implementation. (A README is outside the source search you specified, so this line is recorded only for completeness.)

**Our plan:** write DFS ourselves, as a sequential algorithm. It cannot be cited to any file in GAP or LAGraph. The algorithm is cited to Tarjan (1972), "Depth-first search and linear graph algorithms", SIAM Journal on Computing, vol. 1, no. 2. **TO VERIFY**: the title, journal, volume, pages and DOI are from memory and have not been checked in a library database. Do not use this citation in the report until it is checked.

## 3. Spanning tree

**File and lines that build the parent array** (`src/bfs.cc`, commit `941462c`):

| Line | What it does |
|---|---|
| 118 | `InitParent`: sets each vertex's parent entry to minus its out degree (or -1 when the out degree is 0), meaning "unvisited". |
| 132 | Sets the source's parent to the source itself, the root of the tree. |
| 55 | The pull step writes v as the parent of u, for the first frontier in neighbor v it finds. |
| 79 | The push step writes the parent of v with an atomic `compare_and_swap` that only succeeds if v is still unvisited, so only one thread sets each vertex's parent to u. |
| 176 to 177 | Any parent entry still below -1 is set to -1, which turns every remaining negative value into -1 (unreachable). |
| 178 | The function returns the parent array. |

**Is the parent array a BFS tree?** Yes, from the code and its verifier. The verifier `BFSVerifier` (`src/bfs.cc` lines 196 to 247) runs its own serial BFS from the same source and checks for every reached vertex u that: the source is its own parent with depth 0 (lines 219 to 223); the edge from the parent of u to u exists, by scanning the in neighbor list of u (lines 227 to 235); and the parent's depth is exactly one less (line 229). Unreachable vertices must have parent -1 (line 241). So each reached vertex has one parent at the previous BFS level, which makes a tree rooted at the source over the vertices reachable from it. It is not a forest, and it is not a minimum weight tree (that was out of scope and not searched). The tree is only checked by running the verifier; I did not run GAP's verifier on our own graph, and I have not verified the behavior on a directed graph (not verified).

The tree is read as the set of edges from the parent of v to v, for every vertex v whose parent is not -1 and which is not the source.

## Not verified
- Tarjan (1972) details (TO VERIFY above).
- GAP on a directed input graph, and on `data/graph6.txt`.
- That the pull and push steps give the same tree as each other (parents may differ between runs, since several parents can be valid).

## Update: our own baselines

Added 28 November 2026. The sections above were written before these baselines existed and are not edited.

- Our own sequential breadth first search is written and pushed: `src/bfs_seq.h` and `src/bfs_seq.cpp`, at commit `4aa715a`, together with the shared input validation in `src/graph_check.h` and `src/graph_check.cpp`.
- Our own sequential depth first search is written and pushed: `src/dfs.h` and `src/dfs.cpp`, at commit `736a152` (first added at `a451581`). It is our own code because neither GAP nor LAGraph has a depth first search, as recorded above.
- The check records for both are in `private-notes/verify/bfs_seq/bfs_seq_check.md` and `private-notes/verify/dfs/dfs_check.md`. They are private notes and are not in the repository.
- The baseline for our parallel work is our own sequential BFS. GAP's direction optimizing BFS is a cross check and a reference only: on the cases we ran, our levels equal the levels derived from GAP's parent array (see the BFS check record), and no GAP code is used in our source files.
- The TO VERIFY marker on the Tarjan citation above is unchanged.
