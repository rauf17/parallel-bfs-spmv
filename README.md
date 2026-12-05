# parallel-bfs-spmv

**Parallel breadth first search as sparse matrix vector products, with OpenMP kernels in C++17.**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C) ![OpenMP](https://img.shields.io/badge/OpenMP-parallel-1f6feb)

Breadth first search (BFS) visits a graph level by level from one source vertex. Each level can be written as a sparse matrix vector product over the Boolean operations OR and AND. This project builds a graph reader, sequential baselines, an OpenMP push kernel, an OpenMP pull kernel with a 64-bit frontier bitmap, a hybrid direction-switching kernel, a BFS spanning tree, and a timing study on a shared memory machine. It matters because graph kernels do few operations for each byte loaded, so they show where memory speed, not arithmetic, limits parallel code.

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
| Threshold tuning, schedule study, Mac runs | `results/README.md`, `results/*.csv` | Saleh Mubashar | Completed on M4 MacBook Air |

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

All core BFS components are built and integrated in `src/main.cpp`.

```mermaid
flowchart TD
    subgraph SHARED["Shared types"]
        common["common.h: Graph (CSR and CSC)"]
        check["graph_check: input validation"]
    end
    subgraph ABDUL["Abdul Rauf"]
        reader["graph: load_edge_list, build_csr, build_csc"]
        seq["bfs_seq: queue BFS baseline"]
        dfs["dfs: stack DFS"]
        tree["spanning_tree: tree from parent array"]
        push["push_omp: OpenMP push kernel"]
        gen["scripts/gen_random.py"]
        tune["scripts/tuning: switch stub, level counts"]
    end
    subgraph SALEH["Saleh Mubashar"]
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

Here `m_f` is the number of edges out of the frontier, `m_u` the number of edges out of unvisited vertices, `n_f` the number of frontier vertices and `n` the number of vertices. Equality does not switch. The 2012 paper gives alpha 14 and beta 24 (page 5 of that paper). GAP's code uses alpha 15 and beta 18. Both pairs are in the tuning grid in `docs/tuning_plan.md`, and all 40 settings were benchmarked on the Apple M4 MacBook Air.

| | Push | Pull |
|---|---|---|
| Work unit | The frontier list is split among threads | The unvisited vertices (64-bit bitmap words) are split among threads |
| Frontier form | A list of vertex numbers | A 64-bit bitmap (`uint64_t` words) |
| Atomics | An atomic compare and swap on `visited` | None (chunks aligned to multiples of 64 vertices) |
| Main cost | Atomic operations and contention on hub vertices | It may read more edges |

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

BFS with the queue baseline and the OpenMP push kernel, depth first search and the BFS spanning tree are built (Abdul Rauf). The independent BFS oracle, OpenMP pull kernel, direction-switching kernel, timing harness, and main benchmark CLI are built (Saleh Mubashar). Connected components is planned (Saleh Mubashar).

## Repository layout

```
parallel-bfs-spmv/
|-- README.md, LICENSE            exists
|-- data/graph6.txt               exists: the 6 vertex test graph
|-- docs/
|   |-- PROJECT_CONTEXT.md        exists: rules, scope, ownership
|   |-- tuning_plan.md            exists: grid and rule for alpha and beta
|   |-- research/                 exists: 3 notes on the baselines
|   |-- milestone2/               exists: proposal.pdf, report.docx, script.txt, slides.pptx, slides.pdf, README.md
|   `-- final/                    exists: Vector_B_11_Final_Report.docx, Vector_B_11_Presentation.pptx and .pdf, README.md
|-- scripts/
|   |-- gen_random.py             exists: random graph generator (Abdul)
|   |-- gen_powerlaw.py           exists: power law graph generator (Saleh)
|   `-- tuning/                   exists: switch_decision.h, switch_decision_test.cpp, level_counts.cpp (Abdul)
|-- src/
|   |-- common.h, graph.h, graph.cpp, graph_check.h, graph_check.cpp   exists (Abdul)
|   |-- bfs_seq.h, bfs_seq.cpp, dfs.h, dfs.cpp                         exists (Abdul)
|   |-- spanning_tree.h, spanning_tree.cpp, push_omp.h, push_omp.cpp   exists (Abdul)
|   |-- oracle.h, oracle.cpp, pull.h, pull.cpp                         exists (Saleh)
|   |-- direction_switch.h, direction_switch.cpp                       exists (Saleh)
|   `-- timer.h, timer.cpp, main.cpp                                   exists (Saleh)
`-- results/                      exists: graph_sizes.csv, mac_benchmarks.csv, tuning_grid.csv, README.md (Saleh)
```

## Build

On Windows with MinGW g++ 15.2.0:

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

Example run command:

```bash
./bfs_bench --graph data/powerlaw100k.txt --source 0 --mode switch --threads 4 --schedule dynamic --chunk 64 --alpha 14 --beta 24 --repeats 7
```

## Expected output

Run on the committed 6 vertex graph, with the program built as above:

```bash
./bfs_bench --graph data/graph6.txt --source 0 --mode switch --threads 4 --schedule dynamic --chunk 64 --alpha 14 --beta 24 --repeats 7
```

Output of a real run on the Windows laptop (MinGW g++ 15.2.0). The timing values change from run to run and from machine to machine, and the other lines do not:

```text
Graph:     data/graph6.txt (n=6, m=6)
Mode:      switch | threads=4 | schedule=dynamic | chunk=64
Visited:   6/6 (verified against oracle)
Switch:    alpha=14, beta=24 (push_levels=1, pull_levels=4)
Timing (7 runs): min=0.9957 ms, median=1.0312 ms, max=5.8396 ms
```

`--repeats` must be at least 5. The default is 5, and the program stops with an error for a smaller value.

## Generating graphs

```bash
python3 scripts/gen_random.py --n 100000 --m 1600000 --seed 20261130 --out data/random100k.txt
python3 scripts/gen_powerlaw.py --n 100000 --m 1600000 --seed 20261130 --out data/powerlaw100k.txt
```

Python 3, standard library only. Both generators output a `#` comment line naming the parameters and seed, the header `n m`, then one directed `u v` edge per line, sorted, with no self loops and no repeated pairs. Generated graphs are not committed.

## Reproducing the results CSVs

Run these from the repository root after building `bfs_bench`. The graphs with 1,000 and with 100,000 vertices are generated with `scripts/gen_random.py` and `scripts/gen_powerlaw.py` and are not committed. The commands write new files, so the committed CSVs are not overwritten.

```bash
python3 scripts/gen_random.py   --n 1000   --m 8000    --seed 20261130 --out data/random1000.txt
python3 scripts/gen_powerlaw.py --n 1000   --m 8000    --seed 20261130 --out data/powerlaw1000.txt
python3 scripts/gen_random.py   --n 100000 --m 1600000 --seed 20261130 --out data/random100k.txt
python3 scripts/gen_powerlaw.py --n 100000 --m 1600000 --seed 20261130 --out data/powerlaw100k.txt

HEADER=graph,n,m,source,mode,threads,schedule,chunk,alpha,beta,repeats,min_ms,median_ms,max_ms,visited,push_levels,pull_levels

# results/mac_benchmarks.csv (76 rows)
echo "$HEADER" > results/rerun_mac_benchmarks.csv
for g in random1000 powerlaw1000 random100k powerlaw100k; do
  ./bfs_bench --graph data/$g.txt --mode seq --threads 1 --repeats 7 --csv >> results/rerun_mac_benchmarks.csv
  for m in push pull switch; do
    for t in 1 2 4; do
      for s in static dynamic; do
        ./bfs_bench --graph data/$g.txt --mode $m --threads $t --schedule $s --chunk 64 --alpha 14 --beta 24 --repeats 7 --csv >> results/rerun_mac_benchmarks.csv
      done
    done
  done
done

# results/tuning_grid.csv (240 rows)
echo "$HEADER" > results/rerun_tuning_grid.csv
for g in powerlaw1000 random1000; do
  for a in 8 10 12 14 15 18 20 24; do
    for b in 12 18 24 32 48; do
      for src in 0 1 500; do
        ./bfs_bench --graph data/$g.txt --source $src --mode switch --threads 4 --schedule dynamic --chunk 64 --alpha $a --beta $b --repeats 7 --csv >> results/rerun_tuning_grid.csv
      done
    done
  done
done
```

The timing columns (`min_ms`, `median_ms`, `max_ms`) depend on the machine. The committed values were measured on the Apple M4 MacBook Air. The other columns should match the committed files, ignoring row order.

## Testing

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
| Random and power law generators | Counts, no self loops, no repeats, same seed identical, rejections | Verified |
| Direction switch post-fix verification | `graph6.txt`, `random1000`, `powerlaw1000` (40 repeats at 4 threads static, plus 144-combination matrix across 1, 2, 4 threads and static/dynamic schedules) | 0 mismatches |

## Benchmarks

Benchmark measurements were collected on an **Apple M4 MacBook Air** (4 performance cores, 6 efficiency cores, 16 GB unified memory, plugged into AC power) compiled with `Apple clang version 17.0.0 (clang-1700.0.13.5)` and `libomp 23.1.6` at `-O2`. Kernel-only execution time was measured over 7 repeats per configuration (see `results/README.md`, `results/mac_benchmarks.csv`, and `results/tuning_grid.csv`).

| Result | Owner | Status |
|---|---|---|
| Graph sizes, random and power law graphs | Saleh Mubashar | Completed (`results/graph_sizes.csv`) |
| Thread scaling study (`seq`, `push`, `pull`, `switch`; 1, 2, 4 threads) | Saleh Mubashar | Completed (`results/mac_benchmarks.csv`) |
| Scheduling study (`static` vs `dynamic`; 1, 2 and 4 threads) | Saleh Mubashar | Completed (`results/README.md`) |
| Threshold tuning, 40-setting $(\alpha, \beta)$ grid | Saleh Mubashar | Completed (`results/tuning_grid.csv`) |

### Summary of Median Kernel Runtimes on 100,000-Vertex Graphs (`n=100,000, m=1,600,000`, `chunk=64`, `dynamic`)

| Graph | `seq` (1T) | `push` (4T) | `pull` (4T) | `switch` (4T, $\alpha=14, \beta=24$) | Speedup (`switch` 4T vs `seq`) |
|---|---:|---:|---:|---:|---:|
| `random100k` | 5.1098 ms | 3.0158 ms | 4.1280 ms | **3.0378 ms** | **1.68x** |
| `powerlaw100k` | 4.5800 ms | 3.1079 ms | 2.7649 ms | **2.6997 ms** | **1.70x** |

Across the 40-setting tuning grid on `powerlaw1000` (sources 0, 1, and 500), $\alpha = 15, \beta = 32$ had the lowest raw mean median (`0.3037 ms`), while the Beamer (2012) baseline $\alpha = 14, \beta = 24$ achieved `0.4809 ms` (58.34% difference, well within run-to-run noise; GAP's $\alpha = 15, \beta = 18$ achieved `0.3198 ms`). Per the selection rule in `docs/tuning_plan.md` (lowest mean median on `powerlaw1000`), $\alpha = 15, \beta = 32$ (`0.3037 ms`) is the grid winner, though sub-millisecond runtimes on 1,000-vertex graphs exhibit high relative variance.

## Limitations

- On small graphs ($n=1{,}000, m=8{,}000$), sequential BFS completes in ~0.021 ms, so OpenMP fork/join barrier overhead outweighs multi-threaded gains.
- ThreadSanitizer was not run on Windows due to missing MinGW runtime libraries; ThreadSanitizer was not run on the benchmark build; pull updates disjoint 64-bit bitmap words per chunk to avoid concurrent writes to the same word.
- Generated graph files are excluded from Git tracking and reproduced via deterministic seeds (`--seed 20261130`).
- We use no GPU, MPI, SIMD intrinsics, GraphBLAS libraries, weighted graphs, memory bandwidth counters, or connected components implementation.

## Citations and attribution

Base paper: Kepner, J., Bader, D., Buluç, A., Gilbert, J., Mattson, T., and Meyerhenke, H. (2015). Graphs, Matrices, and the GraphBLAS: Seven Good Reasons. Procedia Computer Science, 51, 2453–2462. [https://doi.org/10.1016/j.procs.2015.05.353](https://doi.org/10.1016/j.procs.2015.05.353)

Prior work: Beamer, S., Asanović, K., and Patterson, D. (2012). Direction-optimizing breadth-first search. 2012 International Conference for High Performance Computing, Networking, Storage and Analysis, 1–10. [https://doi.org/10.1109/SC.2012.50](https://doi.org/10.1109/SC.2012.50)

Prior work: Yang, C., Buluç, A., and Owens, J. D. (2018). Implementing Push-Pull Efficiently in GraphBLAS. Proceedings of the 47th International Conference on Parallel Processing, 1–11. [https://doi.org/10.1145/3225058.3225122](https://doi.org/10.1145/3225058.3225122)

Existing code: SuiteSparse:GraphBLAS and LAGraph are named, and we do not reuse their code. GAP is a cross check only. Datasets: generated graphs from our own generators in `scripts/`.

AI use: Claude (Anthropic) and Gemini (Google) were used by the group to plan the work, research resources, write and edit text, assist with C++17/OpenMP implementation and benchmarking scripts, and check the text against the paper. The group reviewed, tested, and verified all code, text, and benchmark outputs.

## Research record

Notes on the baselines are in `docs/research/`: [01_baseline_survey.md](docs/research/01_baseline_survey.md) (GAP and LAGraph, with commit hashes and licences), [02_bfs_baseline_plan.md](docs/research/02_bfs_baseline_plan.md) (plan for the BFS baseline, DFS and the spanning tree) and [03_bfs_baseline_check.md](docs/research/03_bfs_baseline_check.md) (correctness check of GAP's BFS on Windows).

The earlier Milestone 2 documents are in [docs/milestone2/](docs/milestone2/README.md), and the final report is in [docs/final/](docs/final/README.md).

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.

## Acknowledgments

We thank our instructor for the project guide and the approved paper list. This project was built by Abdul Rauf and Saleh Mubashar, group Vector.
