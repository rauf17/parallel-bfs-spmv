Research record. Not project code. Source repositories are cited by URL and commit hash, and their code is not included in this repository.

# BFS baseline correctness check on Windows

Run on 28 November 2026 on Abdul Rauf's Windows laptop. This checks correctness only. No timings were taken, and nothing here says anything about the Mac. Nothing was committed, and nothing was written outside `private-notes/verify/baselines/abdul/`.

GAP source: `private-notes/verify/baselines/gapbs` at commit `941462c7c42e786e4e006a9211b0576ef78d23f7`, copied unchanged into `abdul/build/` (`bfs.cc` and the 13 headers from `src/`).

## 1. Licence finding

No licence is named in the source. In `src/bfs.cc` and in every header it pulls in (`benchmark.h`, `bitmap.h`, `builder.h`, `command_line.h`, `generator.h`, `graph.h`, `platform_atomics.h`, `pvector.h`, `reader.h`, `sliding_queue.h`, `timer.h`, `util.h`, `writer.h`), the only matches for "SPDX", "License", "BSD", "Copyright" and "GPL" are lines 1 and 2 of each file: "Copyright (c) 2015, The Regents of the University of California (Regents)" and "See LICENSE.txt for license details". There is no SPDX tag, no "BSD" and no "GPL" anywhere in these files. The file named in line 2 does not exist under that name; the repository file is `LICENSE` (copyright line as above, text matching the standard 3 clause BSD terms, which allow modification and redistribution with the notice kept). So: no licence named in source, and nothing forbids modification or redistribution, so I went on to the build. We did not modify GAP's source in any case.

## 2. Build

- Compiler: `g++.exe (x86_64-posix-seh-rev0, Built by MinGW-Builds project) 15.2.0`, from the MinGW `bin` directory (installed outside the repository), added first on PATH inside PowerShell.
- Command, run in `abdul/build/`: `g++ -std=c++17 -O2 -fopenmp driver.cc -o bfs_check.exe`. Result: exit code 0, no warnings or errors, a 191,828 byte executable (first build; the final rebuild after the logging change also exited 0).
- `driver.cc` is our own small wrapper, kept in private-notes only. It renames GAP's `main` with `#define main gap_main`, includes GAP's `bfs.cc` unchanged, and then calls GAP's own `Builder`, `DOBFS` and `BFSVerifier` so the parent array can be printed. `DOBFS` runs with its default alpha = 15 and beta = 18.
- This does not exercise GAP's own `main` and `BenchmarkKernel` path. That path was only smoke tested earlier (see `baseline_survey.md`).
- Running the executable from Git Bash ended in a segmentation fault; the same executable ran correctly from PowerShell with the MinGW directory first on PATH. I did not investigate the cause. All results below come from PowerShell runs.

## 3. Input format

GAP's reader chooses the format from the file suffix (`src/reader.h`, lines 222 to 245). For `.el` it runs `ReadInEL` (lines 50 to 57), which reads pairs of numbers until the input ends, so a file must hold only "u v" pairs. `data/graph6.txt` cannot be read directly: its comment lines and its "6 6" header line would break the reader (the header would be read as an edge from 6 to 6). So I wrote `graphs/graph6.el` with the comment and header removed and the six edges kept in order: 0 1, 0 2, 1 3, 2 3, 3 4, 4 5. The graph is kept directed (the `-s` symmetrize option was not used), and GAP reported `DIRECTED 1`. GAP sizes the graph as the highest vertex id plus one and removes duplicate edges and self loops (`src/builder.h`, lines 141 to 170). The generated graphs have unique edges and no self loops, so GAP kept every edge. `data/graph6.txt` was only read, never changed.

## 4. Graphs

All three are written to `abdul/graphs/` by `graphs/make_graphs.py` (fixed seed 20261128). Nothing was written to `data/`.

| Graph | File | Vertices | Edges | GAP reports | Notes |
|---|---|---|---|---|---|
| 6 vertex test graph | `graph6.el` | 6 | 6 | 6 nodes, 6 edges | converted from `data/graph6.txt` |
| Random directed | `random1000.el` | 1000 | 8000 | 1000 nodes, 8000 edges | uniform random pairs; max in degree 19 |
| Power law directed | `powerlaw1000.el` | 1000 | 8000 | 1000 nodes, 8000 edges | target chosen with weight 1 / (rank + 1); max in degree 695 |

## 5. 6 vertex graph, source 0

- Parent array printed by GAP's `DOBFS` (vertices 0 to 5): `[0, 0, 0, 1, 3, 4]`. (Vertex 3 can have parent 1 or 2; both are valid. This run gave 1.)
- Levels derived from the parent array (level[source] = 0, then level[parent] + 1 in order of increasing level): `[0, 1, 1, 2, 3, 4]`.
- Oracle levels (plain queue BFS in `oracle_check.py`): `[0, 1, 1, 2, 3, 4]`.
- Expected levels: `[0, 1, 1, 2, 3, 4]`.

| Vertex | Level from parents | Oracle level | Result |
|---|---|---|---|
| 0 | 0 | 0 | match |
| 1 | 1 | 1 | match |
| 2 | 1 | 1 | match |
| 3 | 2 | 2 | match |
| 4 | 3 | 3 | match |
| 5 | 4 | 4 | match |

## 6. Results for all graphs (source 0)

Each graph was run with 1 thread and with 4 threads (`OMP_NUM_THREADS`). The 4 thread run only checks that the result does not depend on the thread count; it is not a performance test. Raw output is in `abdul/oracle_results.txt`.

| Graph | Vertices compared | Mismatches | Vertices reached | GAP BFSVerifier | Result |
|---|---|---|---|---|---|
| graph6 | 6 | 0 | 6 | PASS | PASS (1 and 4 threads) |
| random1000 | 1000 | 0 | 1000 | PASS | PASS (1 and 4 threads) |
| powerlaw1000 | 1000 | 0 | 843 | PASS | PASS (1 and 4 threads) |

- **Mismatches:** none, for every vertex of every graph.
- **Unreached vertices:** on `powerlaw1000`, 157 vertices are unreachable from source 0. Both the parent derived levels and the oracle give -1 for all of them, so the unreached case was checked too.
- **Oracle level counts, `random1000`:** level 0: 1, level 1: 6, level 2: 53, level 3: 340, level 4: 563, level 5: 37.
- **Oracle level counts, `powerlaw1000`:** level 0: 1, 1: 5, 2: 32, 3: 122, 4: 228, 5: 241, 6: 131, 7: 60, 8: 19, 9: 3, 10: 1, unreached: 157.
- **Parent edges:** GAP's `BFSVerifier` also checks that each parent has an edge to its child and sits one level earlier, and it passed on all graphs.

## 7. Was the pull step used?

Yes. With GAP's own step log switched on (`-l`, step names only, no times used), the step sequence from source 0 with 1 thread was:
- `graph6`: e bu bu bu bu bu c (starts in pull because the first frontier already exceeds edges to check divided by alpha),
- `random1000`: td td td e bu bu c td,
- `powerlaw1000`: td td td e bu bu bu bu bu c td td td.

Here td is the push step, bu the pull step, e the queue to bitmap conversion and c the bitmap to queue conversion. So the checks cover push, pull and both conversions.

## 8. Not verified

- The Mac build, and anything on macOS. The Windows result does not show that the Mac works.
- GAP's own `main` and `BenchmarkKernel` path with the generated graphs (only the earlier smoke test covered it).
- Behavior with more than 4 threads, or on much larger graphs.
- The cause of the Git Bash segmentation fault.
- No timing was measured or recorded.
