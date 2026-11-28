# parallel-bfs-spmv

**Parallel breadth first search as sparse matrix vector products, with OpenMP push and pull kernels and a direction switch.**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C)
![OpenMP](https://img.shields.io/badge/OpenMP-parallel-1f6feb)
![Milestone 2](https://img.shields.io/badge/Milestone%202-complete-2ea44f)

Breadth first search (BFS) visits a graph level by level from one source vertex, and we write each level as a sparse matrix vector product over the Boolean operations OR and AND. The graph is stored in compressed sparse row (CSR) form, with its transpose in compressed sparse column (CSC) form. We build a sequential baseline and three OpenMP parts, a push kernel, a pull kernel and a switch between them, and we measure speedup and efficiency on a shared memory machine. This matters because graph kernels do few operations for each byte loaded, so they show where memory speed, not arithmetic, limits parallel code.

Status: Milestone 2 proposal and slides are complete. Source code is not yet committed.

## Table of contents

1. [Overview](#overview)
2. [The BFS idea](#the-bfs-idea)
3. [Direction switch](#direction-switch)
4. [Push versus pull](#push-versus-pull)
5. [Base paper](#base-paper)
6. [Prior work](#prior-work)
7. [Our contribution](#our-contribution)
8. [Repository structure](#repository-structure)
9. [Architecture](#architecture)
10. [Team and ownership](#team-and-ownership)
11. [Project roadmap](#project-roadmap)
12. [Requirements](#requirements)
13. [Build and run](#build-and-run)
14. [The 6 vertex test graph](#the-6-vertex-test-graph)
15. [Testing and validation](#testing-and-validation)
16. [Benchmark setup](#benchmark-setup)
17. [Results](#results)
18. [Limitations](#limitations)
19. [Reproducing](#reproducing)
20. [Citations and attribution](#citations-and-attribution)
21. [License](#license)
22. [Acknowledgments](#acknowledgments)

## Overview

BFS is a core operation on graphs. In a sparse graph, most possible edges are absent. The base paper argues that sparse graph kernels such as BFS are memory bound. They do few operations for each byte loaded, so memory speed is the limit.

One BFS level is a sparse matrix vector product, `y = A^T x`, over the Boolean operations OR and AND. Here `A` is the adjacency matrix and `x` is the frontier, the set of vertices found in the last level. A mask removes visited vertices, and the rest form the next frontier. The input is an unweighted directed graph read from a text edge list. CSR holds outgoing neighbors and CSC holds incoming neighbors.

```mermaid
flowchart TD
    A["Edge list text file"] --> B["Build CSR and CSC"]
    B --> C["Frontier holds the source vertex"]
    C --> D{"Push or pull for this level"}
    D -->|"push"| E["Push kernel"]
    D -->|"pull"| F["Pull kernel"]
    E --> G["Update visited and levels"]
    F --> G
    G --> H{"Frontier empty"}
    H -->|"no"| D
    H -->|"yes"| I["Output levels"]
```

### What the project builds

| Part | What it does | Owner | Status |
|---|---|---|---|
| Sequential baseline | Level synchronous, single source BFS written as Boolean sparse matrix vector products | Abdul Rauf | Planned |
| Queue BFS oracle | A plain queue based BFS that checks every result | Saleh Mubashar | Planned |
| OpenMP push kernel | Threads split the frontier, write to private buffers, claim vertices with an atomic test and set, and merge buffers with a prefix sum | Abdul Rauf | Planned |
| OpenMP pull kernel | Threads split the unvisited vertices and scan incoming neighbors on CSC, with no atomics | Saleh Mubashar | Planned |
| Direction switch | Starts in push, switches to pull when `m_f > m_u / alpha`, and back to push when `n_f < n / beta` | Saleh Mubashar | Planned |

TODO(Abdul): update the status column and the status line above when the code is committed.

## The BFS idea

The diagram shows the 6 vertex graph from `data/graph6.txt`. Each box is one BFS level, and the label is the frontier of that level. This is the expected result on the test graph, not a measured result.

```mermaid
flowchart LR
    subgraph L0["Level 0: frontier 0"]
        v0["0"]
    end
    subgraph L1["Level 1: frontier 1 and 2"]
        v1["1"]
        v2["2"]
    end
    subgraph L2["Level 2: frontier 3"]
        v3["3"]
    end
    subgraph L3["Level 3: frontier 4"]
        v4["4"]
    end
    subgraph L4["Level 4: frontier 5"]
        v5["5"]
    end
    v0 --> v1
    v0 --> v2
    v1 --> v3
    v2 --> v3
    v3 --> v4
    v4 --> v5
```

In sets, the frontiers are level 0: {0}, level 1: {1, 2}, level 2: {3}, level 3: {4} and level 4: {5}. Vertex 3 can be reached from both 1 and 2, and it is found once.

## Direction switch

The search starts in push. At each level it checks two counts and may change direction.

```mermaid
stateDiagram-v2
    [*] --> PUSH
    PUSH --> PULL : "m_f > m_u / alpha"
    PULL --> PUSH : "n_f < n / beta"
```

The symbols are `m_f`, the edges out of the frontier, `m_u`, the edges into unvisited vertices, `n_f`, the number of frontier vertices, and `n`, the number of vertices. We start from alpha = 14 and beta = 24, the values Beamer et al. selected for their graph suite (page 5 of their paper). We tune both on our own graphs, and the tuned values belong to our graphs and machine.

## Push versus pull

| | Push | Pull |
|---|---|---|
| Work unit | The frontier list is split among threads, and each thread expands the outgoing edges of its vertices | The unvisited vertices are split among threads, and each thread scans incoming edges |
| Frontier form | A list of vertex numbers | A bitmap, one bit per vertex |
| Atomics needed | Yes, an atomic test and set on `visited`, after a plain read as a cheap filter | None |
| What each thread writes | Its own private buffer, plus the level of each vertex it wins | Only the level and visited entries of the vertices it owns |
| Main cost | Atomic operations, and contention on hub vertices | It may read more edges, because unvisited vertices are scanned again |

## Base paper

Kepner, J., Bader, D., Buluç, A., Gilbert, J., Mattson, T., and Meyerhenke, H. (2015). Graphs, Matrices, and the GraphBLAS: Seven Good Reasons. Procedia Computer Science, 51, 2453–2462. [https://doi.org/10.1016/j.procs.2015.05.353](https://doi.org/10.1016/j.procs.2015.05.353)

The paper shows that BFS is a sparse matrix vector product, and it gives no parallel BFS kernel of its own.

## Prior work

| Work | Topic | Note |
|---|---|---|
| Beamer, Asanović and Patterson (2012), [DOI](https://doi.org/10.1109/SC.2012.50) | Direction optimizing BFS, the push and pull switch | Prior work, not ours |
| Yang, Buluç and Owens (2018), [DOI](https://doi.org/10.1145/3225058.3225122) | Push and pull BFS in a GraphBLAS setting | Prior work, not ours |
| [SuiteSparse:GraphBLAS](https://github.com/DrTimothyAldenDavis/GraphBLAS) | Public implementation, Apache License 2.0 | We do not reuse its code |
| [LAGraph](https://github.com/GraphBLAS/LAGraph) | Public implementation, BSD license | We do not reuse its code |

We name SuiteSparse:GraphBLAS and LAGraph because they exist. We do not use GraphBLAS libraries.

## Our contribution

The switch between push and pull is prior work, so the idea is not ours. Our contribution has three parts.

| Part | What we do | Result |
|---|---|---|
| OpenMP design | Push, pull and the switch on CSR and CSC arrays | Described in Section 4 of the proposal in `docs/milestone2/proposal.pdf` |
| Scheduling study | Static against dynamic OpenMP scheduling on graphs with skewed degrees | TODO(Saleh): results of the schedule study |
| Threshold tuning | Tuning of alpha and beta on our own graphs | TODO(Abdul): results of the threshold tuning |

## Repository structure

```
parallel-bfs-spmv/
|-- README.md                 exists: this file
|-- docs/
|   |-- PROJECT_CONTEXT.md    exists: project rules, scope and ownership
|   |-- milestone2/report.docx   exists: the Milestone 2 proposal, editable
|   |-- milestone2/proposal.pdf  exists: the Milestone 2 proposal as PDF
|   |-- slides.pptx          exists: the final defense slides
|   `-- milestone2/script.txt    exists: the defense speaker script
|-- src/                      planned: C++17 source, one owner per file
|   |-- common.h              planned: shared types and declarations (Abdul)
|   |-- graph.cpp             planned: edge list reader, CSR and CSC builder (Abdul)
|   |-- baseline.cpp          planned: sequential Boolean SpMV BFS (Abdul)
|   |-- push.cpp              planned: OpenMP push kernel (Abdul)
|   |-- oracle.cpp            planned: queue BFS and level array checker (Saleh)
|   |-- pull.cpp              planned: OpenMP pull kernel with frontier bitmap (Saleh)
|   |-- direction_switch.cpp  planned: the switch and list and bitmap conversion (Saleh)
|   |-- timer.cpp             planned: timing harness, kernel only (Saleh)
|   `-- main.cpp              planned: command line options, loading, running, printing (Saleh)
|-- scripts/                  planned: graph generators and run scripts
|-- data/
|   `-- graph6.txt            exists: the 6 vertex test graph
`-- results/                  planned: raw timing output and graph sizes from our own runs
```

## Architecture

Every file below is planned. None exists yet in `src/`.

```mermaid
flowchart TD
    subgraph ABDUL["Abdul Rauf"]
        common["common.h (planned)"]
        graphcpp["graph.cpp (planned)"]
        base["baseline.cpp (planned)"]
        push["push.cpp (planned)"]
    end
    subgraph SALEH["Saleh Mubashar"]
        main["main.cpp (planned)"]
        oracle["oracle.cpp (planned)"]
        pull["pull.cpp (planned)"]
        dswitch["direction_switch.cpp (planned)"]
        timer["timer.cpp (planned)"]
    end
    main --> graphcpp
    main --> base
    main --> dswitch
    main --> oracle
    main --> timer
    dswitch --> push
    dswitch --> pull
    common -.-> graphcpp
    common -.-> push
    common -.-> pull
```

The dotted lines show that `common.h` is shared by the other files. A change to it needs agreement from both members.

## Team and ownership

| Member | Source files | Other work | Proposal sections |
|---|---|---|---|
| Abdul Rauf | `common.h`, `graph.cpp`, `baseline.cpp`, `push.cpp` | Random graph generator in `scripts/`, correctness tests on small and random graphs, switch threshold tuning | Sections 1 to 4 |
| Saleh Mubashar | `oracle.cpp`, `pull.cpp`, `direction_switch.cpp`, `timer.cpp`, `main.cpp` | Power law graph generator in `scripts/`, timing harness and bandwidth measurement, static against dynamic schedule study | Sections 4.6, 4.7, 5 and 6 |

Both members review every part of the project. Both must be able to explain every section and every part of the code.

## Project roadmap

```mermaid
timeline
    title Course schedule
    17 November 2026 : Milestone 1 project selection, done
    23 November 2026 : Milestone 2 proposal, done
    25 November 2026 : Defense
    4 December 2026 : Final submission
```

The implementation work has no dates of its own here. Each row below is still open.

| Owner | Work |
|---|---|
| TODO(Abdul) | Reader, CSR and CSC builder, baseline, push kernel, random generator, correctness tests, threshold tuning |
| TODO(Saleh) | Oracle, pull kernel, direction switch, power law generator, timing harness, schedule study |

## Requirements

We write C++17 with OpenMP and use only features that both compilers support. Use GCC or Clang with OpenMP. Both builds use the same optimization level, `-O2`.

| Platform | Compiler | Notes |
|---|---|---|
| macOS | Clang with libomp | Apple's default clang has no OpenMP. Install libomp with `brew install libomp`. TODO(Saleh): record the clang and libomp versions. |
| Windows | MinGW GCC | Used for debugging and correctness only. TODO(Abdul): record the GCC version. |

Build on macOS:

```
clang++ -std=c++17 -O2 -Xpreprocessor -fopenmp -I"$(brew --prefix libomp)/include" -L"$(brew --prefix libomp)/lib" -lomp src/main.cpp src/graph.cpp src/baseline.cpp src/push.cpp src/pull.cpp src/oracle.cpp src/direction_switch.cpp src/timer.cpp -o bfs
```

Build on Windows:

```
g++ -std=c++17 -O2 -fopenmp src/main.cpp src/graph.cpp src/baseline.cpp src/push.cpp src/pull.cpp src/oracle.cpp src/direction_switch.cpp src/timer.cpp -o bfs.exe
```

The source files in these commands are planned and do not exist yet. Every result records the compiler version it came from.

## Build and run

Build with the commands above. Thread count, schedule type and chunk size are command line options, so one binary runs every experiment. The program reads an unweighted directed graph from a text edge list and prints the BFS level of every vertex.

```
TODO(Abdul): exact run commands
```

TODO(Abdul): program input format and expected output.

## The 6 vertex test graph

`data/graph6.txt` is a small directed graph that we can check by hand. It has 6 vertices, numbered 0 to 5, and the source vertex is 0. Line 1 is a comment. Line 2 gives the vertex count and the edge count. Each later line is one directed edge, from a vertex to a vertex.

```
# 6-vertex hand-checkable test graph, directed. Source vertex: 0.
6 6
0 1
0 2
1 3
2 3
3 4
4 5
```

Expected BFS levels from source 0:

| Vertex | 0 | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|---|
| Level | 0 | 1 | 1 | 2 | 3 | 4 |

## Testing and validation

The oracle is a queue based BFS in `src/oracle.cpp`. Every parallel result is checked against it by comparing the level of every vertex. The first check is the 6 vertex graph above, where the levels must match the table. After that we test random graphs and power law graphs. TODO(Saleh): test commands and results for the random and power law graphs.

## Benchmark setup

| Item | Value |
|---|---|
| Benchmark machine | Apple M4 MacBook Air |
| Cores | 4 performance and 6 efficiency |
| Memory | 16 GB RAM |
| Operating system | macOS 26.5.2 |
| Threads | 1, 2 and 4, on performance cores only |
| Timing rule | Kernel only, median of at least 5 runs |
| Compiler and flags | TODO(Saleh): record the compiler version and flags for each result |
| Debugging machine | Windows laptop with an Intel i7-6600U, 2 cores, 4 threads, 16 GB RAM and MinGW GCC. It is for debugging and correctness only. |

Keep the laptop plugged in. The Air has no fan, so long runs can slow down. We leave pauses between runs and report the variance. TODO(Saleh): all measured results.

## Results

Every number in this section comes from our own runs on the benchmark machine. We do not copy numbers from the paper or from any repository. Speedup is serial time divided by parallel time. Efficiency is speedup divided by the thread count.

Graph sizes:

| Graph | Vertices | Edges |
|---|---|---|
| Random graph | TODO(Abdul) | TODO(Abdul) |
| Power law graph | TODO(Saleh) | TODO(Saleh) |

Scheduling study, median kernel time, speedup and efficiency:

| Threads | Static | Dynamic | Push only |
|---|---|---|---|
| 1 | TODO(Saleh) | TODO(Saleh) | TODO(Saleh) |
| 2 | TODO(Saleh) | TODO(Saleh) | TODO(Saleh) |
| 4 | TODO(Saleh) | TODO(Saleh) | TODO(Saleh) |

Threshold tuning:

| Graph | Best alpha | Best beta |
|---|---|---|
| Random graph | TODO(Abdul) | TODO(Abdul) |
| Power law graph | TODO(Abdul) | TODO(Abdul) |

## Limitations

Speedup may stay below 2 on this machine. The kernels are likely memory bound, so a modest or negative speedup is possible, and we will explain it from our measurements. We use no GPU, no MPI and no SIMD intrinsics. We use no edge based decomposition, so a single hub vertex can limit load balance. We also leave out OpenCL, weighted graphs, PageRank, multisource BFS, distributed memory and GraphBLAS libraries. Generated graphs are not committed to git.

## Reproducing

TODO(Abdul): the exact steps to generate the graphs, build the program, run every experiment and collect the results.

Generated graphs use a fixed seed, which is written in the run script, so both members get the same graph. Generated graphs are not committed to git. Only `data/graph6.txt` is committed. The vertex and edge counts of each generated graph are recorded in `results/`.

## Citations and attribution

Base paper: Kepner, J., Bader, D., Buluç, A., Gilbert, J., Mattson, T., and Meyerhenke, H. (2015). Graphs, Matrices, and the GraphBLAS: Seven Good Reasons. Procedia Computer Science, 51, 2453–2462. [https://doi.org/10.1016/j.procs.2015.05.353](https://doi.org/10.1016/j.procs.2015.05.353)

Prior work: Beamer, S., Asanović, K., and Patterson, D. (2012). Direction-optimizing breadth-first search. 2012 International Conference for High Performance Computing, Networking, Storage and Analysis, 1–10. [https://doi.org/10.1109/SC.2012.50](https://doi.org/10.1109/SC.2012.50)

Prior work: Yang, C., Buluç, A., and Owens, J. D. (2018). Implementing Push-Pull Efficiently in GraphBLAS. Proceedings of the 47th International Conference on Parallel Processing, 1–11. [https://doi.org/10.1145/3225058.3225122](https://doi.org/10.1145/3225058.3225122)

Existing code: SuiteSparse:GraphBLAS and LAGraph are named, and we do not reuse their code.

Datasets: generated graphs from our own generators in `scripts/`.

AI use: Claude (Anthropic) is the only AI tool the group used. We used it to plan the work, to research resources, to draft and edit the text of the proposal, and to check drafts against the paper. The group reviewed all content and is responsible for it. See Section 6 of `docs/milestone2/proposal.pdf`. TODO(Abdul): update this disclosure for the code and report at final submission.

## Research record

Notes on the baseline and how it was checked are kept in `docs/research/`:

- [01_baseline_survey.md](docs/research/01_baseline_survey.md): survey of the GAP Benchmark Suite and LAGraph, with commit hashes and licences.
- [02_bfs_baseline_plan.md](docs/research/02_bfs_baseline_plan.md): plan for the BFS baseline, DFS and the BFS spanning tree, with the source lines they come from.
- [03_bfs_baseline_check.md](docs/research/03_bfs_baseline_check.md): correctness check of GAP's BFS on Windows.

The baseline is the GAP Benchmark Suite's direction optimizing BFS, cited by URL and commit hash. Its licence is not confirmed in its source and is recorded in the research record.

## License

This project is licensed under the MIT License. See the LICENSE file for details.

## Acknowledgments

We thank our instructor for the project guide and the approved paper list. This project was built by Abdul Rauf and Saleh Mubashar, group Vector.
