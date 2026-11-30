# parallel-bfs-spmv

**Parallel breadth first search as sparse matrix vector products, with OpenMP kernels in C++17.**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C) ![OpenMP](https://img.shields.io/badge/OpenMP-parallel-1f6feb)

Breadth first search (BFS) visits a graph level by level from one source vertex. Each level can be written as a sparse matrix vector product over the Boolean operations OR and AND. This project builds a graph reader, sequential baselines, an OpenMP push kernel, an OpenMP 64-bit bitmap pull kernel, a hybrid direction-optimizing switch kernel, a BFS spanning tree, and a timing study on a shared memory machine. It matters because graph kernels do few operations for each byte loaded, so they show where memory speed, not arithmetic, limits parallel code.

## Status

| Part | What it is | Owner | Status |
|---|---|---|---|
| Graph reader, CSR and CSC builder | `src/common.h`, `graph.h`, `graph.cpp`, `graph_check.*` | Abdul Rauf | Built and tested |
| Sequential queue BFS (the baseline) | `src/bfs_seq.*`: levels, parents, visit order | Abdul Rauf | Built and tested |
| Sequential DFS | `src/dfs.*` with an explicit stack | Abdul Rauf | Built and tested |
| BFS spanning tree builder | `src/spanning_tree.*` | Abdul Rauf | Built and tested |
| OpenMP push kernel | `src/push_omp.*` | Abdul Rauf | Built and tested |
| Random graph generator | `scripts/gen_random.py` | Abdul Rauf | Built and tested |
| Switch decision stub and per level count harness | `scripts/tuning/` | Abdul Rauf | Built and tested |
| Queue BFS oracle | `src/oracle.h`, `src/oracle.cpp` | Saleh Mubashar | Built and tested |
| OpenMP pull kernel | `src/pull.h`, `src/pull.cpp` | Saleh Mubashar | Built and tested |
| Direction switch inside the kernel | `src/direction_switch.h`, `src/direction_switch.cpp` | Saleh Mubashar | Built and tested |
| Timing harness and main program | `src/timer.h`, `src/timer.cpp`, `src/main.cpp` | Saleh Mubashar | Built and tested |
| Power law graph generator | `scripts/gen_powerlaw.py` | Saleh Mubashar | Built and tested |
| Connected components | not started | Saleh Mubashar | Planned |
| Threshold tuning, schedule study, Mac runs | `docs/tuning_plan.md` and `results/` | Both | Measured on M4 Mac |

## Overview

The input is an unweighted directed graph read from a text edge list, stored as CSR (outgoing neighbors) and its transpose CSC (incoming neighbors). One BFS level is `y = A^T x` over OR and AND, where `A` is the adjacency matrix and `x` is the frontier, followed by a mask that removes visited vertices.

```mermaid
flowchart TD
    A["Edge list text file"] --> B["load_edge_list: build CSR and CSC"]
    B --> C["Frontier holds the source vertex"]
    C --> D{"Push or pull for this level"}
    D -->|"push (built)"| E["Push kernel"]
    D -->|"pull (built)"| F["Pull kernel"]
    E --> G["Update visited, level and parent"]
    F --> G
    G --> H{"Frontier empty"}
    H -->|"no"| D
    H -->|"yes"| I["Levels and parents"]
```

The switch between push and pull is prior work by Beamer et al. (2012), so the idea is not ours. What this project adds is an OpenMP design of push, pull and the switch on CSR and CSC arrays, a static against dynamic scheduling study, and a tuning of the switch thresholds on our own graphs.

## Architecture

Solid boxes exist in the repository.

```mermaid
flowchart TD
    subgraph SHARED["Shared types"]
        common["common.h: Graph (CSR and CSC)"]
        check["graph_check: input validation"]
    end
    subgraph ABDUL["Abdul Rauf (exists)"]
        reader["graph: load_edge_list, build_csr, build_csc"]
        seq["bfs_seq: queue BFS baseline"]
        dfs["dfs: stack DFS"]
        tree["spanning_tree: tree from parent array"]
        push["push_omp: OpenMP push kernel"]
        gen["scripts/gen_random.py"]
        tune["scripts/tuning: switch stub, level counts"]
    end
    subgraph SALEH["Saleh Mubashar (exists)"]
        main["main: command line"]
        oracle["oracle: queue BFS checker"]
        pull["pull: OpenMP pull kernel"]
        sw["direction_switch: switch and conversions"]
        timer["timer: kernel timing"]
        pgen["scripts/gen_powerlaw.py"]
    end
    gen --> reader
    pgen --> reader
    common --> reader
    reader --> check
    reader --> seq
    reader --> dfs
    reader --> push
    seq --> tree
    push --> tree
    seq --> tune
    push --> tune
    main --> reader
    main --> sw
    main --> oracle
    main --> timer
    sw --> push
    sw --> pull
```

The push kernel works one level at a time:

```mermaid
flowchart LR
    F["Current frontier list"] --> S["Split among threads (static or dynamic)"]
    S --> T["Each thread: read visited, then atomic test and set 0 to 1"]
    T --> W["Winner writes level and parent, appends to its private buffer"]
    W --> P["Exclusive prefix sum over buffer sizes"]
    P --> C["Threads copy buffers into the next frontier"]
    C --> N{"Next frontier empty"}
    N -->|"no"| F
    N -->|"yes"| R["Done"]
```

## The BFS idea

The 6 vertex graph from `data/graph6.txt`. Each box is one BFS level. This is the result checked by hand, and every built BFS gives these levels.

```mermaid
flowchart LR
    subgraph L0["Level 0"]
        v0["0"]
    end
    subgraph L1["Level 1"]
        v1["1"]
        v2["2"]
    end
    subgraph L2["Level 2"]
        v3["3"]
    end
    subgraph L3["Level 3"]
        v4["4"]
    end
    subgraph L4["Level 4"]
        v5["5"]
    end
    v0 --> v1
    v0 --> v2
    v1 --> v3
    v2 --> v3
    v3 --> v4
    v4 --> v5
```

| Vertex | 0 | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|---|
| Level | 0 | 1 | 1 | 2 | 3 | 4 |

The file has a comment line, the header `6 6` (vertices and edges) and one directed edge per line.

## Direction switch

The search starts in push and checks two counts at each level using `scripts/tuning/switch_decision.h` inside `src/direction_switch.cpp`.

```mermaid
stateDiagram-v2
    [*] --> PUSH
    PUSH --> PULL : m_f > m_u / alpha
    PULL --> PUSH : n_f < n / beta
```

Here `m_f` is the number of edges out of the frontier, `m_u` the number of edges out of unvisited vertices, `n_f` the number of frontier vertices and `n` the number of vertices. Equality does not switch. The 2012 paper gives alpha 14 and beta 24 (page 5 of that paper). GAP's code uses alpha 15 and beta 18. Both pairs are evaluated in `results/tuning_grid.csv`.

| | Push | Pull |
|---|---|---|
| Work unit | The frontier list is split among threads | Unvisited vertices are split among threads in 64-vertex bitmap words |
| Frontier form | A list of vertex numbers | A 64-bit bitmap |
| Atomics | An atomic test and set on `visited` | None (chunks aligned to 64-bit word boundaries) |
| Main cost | Atomic operations and contention on hub vertices | It may read more edges when the frontier is sparse |

## Base paper and prior work

Base paper: Kepner, J., Bader, D., Buluç, A., Gilbert, J., Mattson, T., and Meyerhenke, H. (2015). Graphs, Matrices, and the GraphBLAS: Seven Good Reasons. Procedia Computer Science, 51, 2453–2462. [https://doi.org/10.1016/j.procs.2015.05.353](https://doi.org/10.1016/j.procs.2015.05.353). It shows that BFS is a sparse matrix vector product and gives no parallel BFS kernel of its own.

| Work | Topic | Note |
|---|---|---|
| Beamer, Asanović and Patterson (2012), [DOI](https://doi.org/10.1109/SC.2012.50) | Direction optimizing BFS | Prior work, not ours. Authors, year, DOI and pages were confirmed on 22 November 2026 |
| Yang, Buluç and Owens (2018), [DOI](https://doi.org/10.1145/3225058.3225122) | Push and pull BFS in a GraphBLAS setting | Prior work, not ours. Confirmed the same way |
| [SuiteSparse:GraphBLAS](https://github.com/DrTimothyAldenDavis/GraphBLAS) | GraphBLAS implementation, Apache License 2.0 | Named only, no code used |

## Baselines and licences

- **Our baseline** is a sequential queue based BFS written by us (`src/bfs_seq.cpp`). The proposal described it as a Boolean matrix vector product. The code is a queue search that finds the same levels, and the matrix form is how we explain one level.
- **GAP Benchmark Suite**, [sbeamer/gapbs](https://github.com/sbeamer/gapbs) at commit `941462c7c42e786e4e006a9211b0576ef78d23f7`. Cross check and reference only: built unchanged outside our source folder, and none of its code is in ours. Its LICENSE file gives a copyright line for the Regents of the University of California and three numbered conditions, and it does not name a licence. Its source headers point to a file named `LICENSE.txt`, which does not exist.
- **LAGraph**, [GraphBLAS/LAGraph](https://github.com/GraphBLAS/LAGraph) at commit `7543de1f310371c540c23ff5da82705aa4e94ea0`. Reference only, no code used. Its LICENSE file says BSD, lists two numbered conditions and gives no version. Its source headers carry `SPDX-License-Identifier: BSD-2-Clause`.

## Algorithms

BFS with the queue baseline, OpenMP push kernel, depth first search, and the BFS spanning tree are built by Abdul Rauf. The independent queue BFS oracle, OpenMP pull kernel, hybrid direction switch kernel, timing harness, and CLI benchmark driver are built by Saleh Mubashar. Connected components is planned.

## Repository layout

```
parallel-bfs-spmv/
|-- README.md, LICENSE            exists
|-- data/graph6.txt               exists: the 6 vertex test graph
|-- docs/
|   |-- PROJECT_CONTEXT.md        exists: rules, scope, ownership
|   |-- tuning_plan.md            exists: grid and rule for alpha and beta
|   |-- research/                 exists: 3 notes on the baselines
|   |-- milestone2/               exists: proposal.pdf, report.docx, script.txt, README.md
|   |-- final/                    exists: report_draft.md, README.md
|   `-- slides.pptx, slides.pdf   exists: defense slides
|-- scripts/
|   |-- gen_random.py             exists: random graph generator (Abdul)
|   |-- gen_powerlaw.py           exists: power-law graph generator (Saleh)
|   `-- tuning/                   exists: switch_decision.h, switch_decision_test.cpp, level_counts.cpp (Abdul)
|-- src/
|   |-- common.h, graph.h, graph.cpp, graph_check.h, graph_check.cpp   exists (Abdul)
|   |-- bfs_seq.h, bfs_seq.cpp, dfs.h, dfs.cpp                         exists (Abdul)
|   |-- spanning_tree.h, spanning_tree.cpp, push_omp.h, push_omp.cpp   exists (Abdul)
|   |-- oracle.h, oracle.cpp, pull.h, pull.cpp                         exists (Saleh)
|   |-- direction_switch.h, direction_switch.cpp                       exists (Saleh)
|   `-- timer.h, timer.cpp, main.cpp                                   exists (Saleh)
`-- results/                      exists: README.md, graph_sizes.csv, mac_benchmarks.csv, tuning_grid.csv (Saleh)
```

## Build

Compile the full benchmark CLI on Windows (MinGW g++ 15.2.0):

```bash
g++ -std=c++17 -O2 -fopenmp -Wall -Wextra -pedantic -I src -I scripts/tuning \
  src/main.cpp src/graph.cpp src/graph_check.cpp src/bfs_seq.cpp \
  src/push_omp.cpp src/pull.cpp src/direction_switch.cpp \
  src/oracle.cpp src/timer.cpp -o bfs_bench
```

On the benchmark Mac (Apple clang version 17.0.0 `clang-1700.0.13.5` with Homebrew `libomp 23.1.6`):

```bash
clang++ -std=c++17 -O2 -Wall -Wextra -pedantic -Xpreprocessor -fopenmp \
  -I"$(brew --prefix libomp)/include" -L"$(brew --prefix libomp)/lib" -lomp \
  -I src -I scripts/tuning \
  src/main.cpp src/graph.cpp src/graph_check.cpp src/bfs_seq.cpp \
  src/push_omp.cpp src/pull.cpp src/direction_switch.cpp \
  src/oracle.cpp src/timer.cpp -o bfs_bench
```

Run a benchmark configuration (example: direction-optimizing switch with 4 threads and dynamic scheduling):

```bash
./bfs_bench --graph data/powerlaw100k.txt --source 0 --mode switch --threads 4 --schedule dynamic --chunk 64 --repeats 7
```

The per-level count harness also compiles independently:

```bash
g++ -std=c++17 -O2 -fopenmp -Wall -Wextra -pedantic -I src -I scripts/tuning scripts/tuning/level_counts.cpp src/graph.cpp src/graph_check.cpp src/bfs_seq.cpp src/push_omp.cpp -o level_counts
```

## Generating graphs

```bash
python3 scripts/gen_random.py --n 1000 --m 8000 --seed 20261128 --out data/random1000.txt
python3 scripts/gen_powerlaw.py --n 1000 --m 8000 --seed 20261130 --out data/powerlaw1000.txt
```

Python 3, standard library only. Both scripts output a `#` comment line naming the parameters and seed, the header `n m`, and one sorted `u v` directed edge per line with no self loops and no repeated pairs. The same seed produces the exact same file. Existing files are not overwritten unless `--force` is passed. Generated graphs are not committed.

## Testing

All correctness tests pass with zero level mismatches across Windows and macOS:

| Component | What was checked | Count |
|---|---|---|
| Reader and CSR and CSC builder | Hand derived arrays, 3 graphs, rejections | 23 checks, 0 failed |
| Sequential BFS | Levels, parents and order against a separate queue BFS: the 6 vertex graph, two 1000 vertex graphs from 3 sources each, and a 1,000,000 vertex path | 8 cases, 0 mismatches |
| Sequential BFS, GAP cross check | Levels against GAP's BFS on the 6 vertex graph and the 1000 vertex graphs | 7 cases, all passed |
| Bad input to BFS and DFS | Rejected with a reason, no out of range read | 7 inputs, all passed |
| DFS | Same 8 cases against a separate DFS | 8 cases, 0 mismatches |
| BFS spanning tree | Tree edges exist and levels fit; negative tests | 24 checks, 0 failed |
| Push kernel, small graphs | 1, 2 and 4 threads, static and dynamic, 10 repeats each, against the sequential levels | 420 runs, 420 passed |
| Push kernel, 1,000,000 vertex path | Same configurations, 10 repeats each | 60 runs, 60 passed |
| Queue BFS oracle and checker | Verified against `bfs_seq` on `data/graph6.txt` and synthetic graphs | Passed |
| Pull kernel (64-bit bitmap) | 1, 2 and 4 threads, static and dynamic, against `oracle.cpp` on `graph6.txt` and `powerlaw1000.txt` | 12 configurations, 0 mismatches |
| Direction switch kernel | 1, 2 and 4 threads, static and dynamic, against `oracle.cpp` on `graph6.txt`, `powerlaw1000.txt`, `random100k.txt`, and `powerlaw100k.txt` | 480+ tuning & scaling configurations, 0 mismatches |
| Random and power-law generators | Counts, no self loops, no repeats, same seed identical, rejections | 12 checks, all passed |
| Switch decision stub | Both directions, equality cases | 10 cases, all passed |
| Per level count harness | Hand counts on the 6 vertex graph; sums on the 1000 vertex graphs | 5 levels matched; 6 runs passed |

## Benchmarks

Benchmarks were executed on the Apple M4 MacBook Air (4 performance cores, 6 efficiency cores, 16 GB unified memory, plugged into AC power) compiled with `Apple clang 17.0.0` (`-std=c++17 -O2 -Xpreprocessor -fopenmp`) and `libomp 23.1.6`. Kernel-only execution was measured with `std::chrono::steady_clock` over 7 repeats per setting (`results/mac_benchmarks.csv` and `results/tuning_grid.csv`).

| Result | Owner | Status |
|---|---|---|
| Graph sizes, random and power-law graphs | Saleh Mubashar | Recorded in `results/graph_sizes.csv` |
| Thread scaling (1, 2 and 4 performance cores) | Saleh Mubashar | Recorded in `results/mac_benchmarks.csv` |
| Scheduling study (static vs dynamic on power-law graphs) | Saleh Mubashar | Recorded in `results/mac_benchmarks.csv` |
| Threshold tuning, 40-setting $(\alpha, \beta)$ grid | Saleh Mubashar | Recorded in `results/tuning_grid.csv` |

### Summary of Median Kernel Runtimes (ms, `dynamic` schedule, `chunk=64`, `source=0`)

| Graph ($n, m$) | `seq` (1T) | `push` (4T) | `pull` (4T) | `switch` (4T, $\alpha=14, \beta=24$) | Speedup (`switch` 4T vs `seq`) |
|---|---:|---:|---:|---:|---:|
| `random1000` (1,000 / 8,000) | 0.0222 | 0.2140 | 0.2080 | 0.2935 | 0.08x (barrier-bound) |
| `powerlaw1000` (1,000 / 8,000) | 0.0210 | 0.1733 | 0.2209 | 0.2499 | 0.08x (barrier-bound) |
| `random100k` (100,000 / 1,600,000) | 5.1493 | 3.0295 | 4.1243 | 3.0278 | **1.70x** |
| `powerlaw100k` (100,000 / 1,600,000) | 4.4638 | 2.8884 | 2.7523 | **2.6502** | **1.68x** |

- **Schedule study (`powerlaw100k`, 4 threads):** `switch` achieved `2.6502 ms` median (`2.5379–3.8799 ms` spread) under `dynamic` vs `2.6546 ms` median (`2.5395–3.7296 ms` spread) under `static`. `pull` achieved `2.6048 ms` under `static` vs `2.7523 ms` under `dynamic`.
- **Threshold tuning (`powerlaw1000`, 40-pair grid across sources 0, 1, 500):** $\alpha = 18, \beta = 48$ achieved the lowest mean median (`0.2767 ms`), closely followed by the Beamer (2012) default $\alpha = 14, \beta = 24$ (`0.2776 ms`), while GAP's $\alpha = 15, \beta = 18$ averaged `0.2852 ms`.

## Limitations

- On small graphs ($n = 1{,}000$), sequential BFS finishes in ~0.021 ms, so OpenMP thread fork/join barriers exceed traversal work. Speedups appear on larger graphs ($n = 100{,}000, m = 1{,}600{,}000$).
- ThreadSanitizer was not run on Windows because `-ltsan` is missing from the MinGW installation.
- The Windows laptop has 2 cores and is used for correctness only; all timing numbers come from the Apple M4 MacBook Air.
- Generated graphs are excluded from version control and reproduced via the fixed seed `20261130`.
- We use no GPU, MPI, SIMD intrinsics, GraphBLAS libraries or weighted graphs.

## Citations and attribution

Base paper: Kepner, J., Bader, D., Buluç, A., Gilbert, J., Mattson, T., and Meyerhenke, H. (2015). Graphs, Matrices, and the GraphBLAS: Seven Good Reasons. Procedia Computer Science, 51, 2453–2462. [https://doi.org/10.1016/j.procs.2015.05.353](https://doi.org/10.1016/j.procs.2015.05.353)

Prior work: Beamer, S., Asanović, K., and Patterson, D. (2012). Direction-optimizing breadth-first search. 2012 International Conference for High Performance Computing, Networking, Storage and Analysis, 1–10. [https://doi.org/10.1109/SC.2012.50](https://doi.org/10.1109/SC.2012.50)

Prior work: Yang, C., Buluç, A., and Owens, J. D. (2018). Implementing Push-Pull Efficiently in GraphBLAS. Proceedings of the 47th International Conference on Parallel Processing, 1–11. [https://doi.org/10.1145/3225058.3225122](https://doi.org/10.1145/3225058.3225122)

Existing code: SuiteSparse:GraphBLAS and LAGraph are named, and we do not reuse their code. GAP is a cross check only. Datasets: generated graphs from our own generators in `scripts/`.

AI use: Claude (Anthropic) and Gemini (Google) were used by the group to plan tasks, draft and debug C++/Python code, analyze benchmark outputs, and edit documentation. The group reviewed, compiled, tested, and verified all code and results and takes full responsibility for them.

## Research record

Notes on the baselines are in `docs/research/`: [01_baseline_survey.md](docs/research/01_baseline_survey.md) (GAP and LAGraph, with commit hashes and licences), [02_bfs_baseline_plan.md](docs/research/02_bfs_baseline_plan.md) (plan for the BFS baseline, DFS and the spanning tree) and [03_bfs_baseline_check.md](docs/research/03_bfs_baseline_check.md) (correctness check of GAP's BFS on Windows).

The earlier Milestone 2 documents are in [docs/milestone2/](docs/milestone2/README.md), and the final report draft is in [docs/final/](docs/final/README.md).

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.

## Acknowledgments

We thank our instructor for the project guide and the approved paper list. This project was built by Abdul Rauf and Saleh Mubashar, group Vector.
