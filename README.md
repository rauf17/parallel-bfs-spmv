# parallel-bfs-spmv

Parallel breadth first search expressed as sparse matrix vector products on compressed sparse row graphs, with an OpenMP push kernel, a pull kernel and a direction switch.

This research project studies breadth first search (BFS) on large sparse graphs. We write BFS as repeated sparse matrix vector products over the Boolean operations OR and AND. The graph is stored in compressed sparse row (CSR) form, with its transpose in compressed sparse column (CSC) form. We build a sequential baseline and three OpenMP parts, a push kernel, a pull kernel and a switch between them, and we measure speedup and efficiency on a shared memory machine.

## Table of contents

1. [Overview](#overview)
2. [Base paper](#base-paper)
3. [Prior work](#prior-work)
4. [Our contribution](#our-contribution)
5. [Repository structure](#repository-structure)
6. [Team and ownership](#team-and-ownership)
7. [Requirements](#requirements)
8. [Build and run](#build-and-run)
9. [The 6 vertex test graph](#the-6-vertex-test-graph)
10. [Testing and validation](#testing-and-validation)
11. [Benchmark setup](#benchmark-setup)
12. [Results](#results)
13. [Limitations](#limitations)
14. [Reproducing](#reproducing)
15. [Citations and attribution](#citations-and-attribution)
16. [License](#license)
17. [Acknowledgments](#acknowledgments)

## Overview

### The problem

BFS visits a graph level by level, starting from one source vertex. It is a core operation on graphs. In a sparse graph, most possible edges are absent. The base paper argues that sparse graph kernels such as BFS are memory bound. They do few operations for each byte loaded, so memory speed is the limit.

### The approach

One BFS level is a sparse matrix vector product, `y = A^T x`, over the Boolean operations OR and AND. Here `A` is the adjacency matrix and `x` is the frontier, the set of vertices found in the last level. A mask removes visited vertices, and the rest form the next frontier. In the push direction, each frontier vertex follows its outgoing edges. In the pull direction, each unvisited vertex looks for a parent in the frontier. The input is an unweighted directed graph read from a text edge list. CSR holds outgoing neighbors and CSC holds incoming neighbors.

### What the project builds

| Part | What it does | Owner | Status |
|---|---|---|---|
| Sequential baseline | Level synchronous, single source BFS written as Boolean sparse matrix vector products | Abdul Rauf | Planned |
| Queue BFS oracle | A plain queue based BFS that checks every result | Saleh Mubashar | Planned |
| OpenMP push kernel | Threads split the frontier, write to private buffers, claim vertices with an atomic test and set, and merge buffers with a prefix sum | Abdul Rauf | Planned |
| OpenMP pull kernel | Threads split the unvisited vertices and scan incoming neighbors on CSC, with no atomics | Saleh Mubashar | Planned |
| Direction switch | Starts in push, switches to pull when `m_f > m_u / alpha`, and back to push when `n_f < n / beta` | Saleh Mubashar | Planned |

The symbols are `m_f`, the edges out of the frontier, `m_u`, the edges into unvisited vertices, `n_f`, the number of frontier vertices, and `n`, the number of vertices. We start from alpha = 14 and beta = 24 (TO VERIFY) and tune both on our own graphs.

Status: the proposal drafts are in `docs/`, and no source code is committed yet. TODO(Abdul): update this status when the code is committed.

## Base paper

Kepner, J., Bader, D., Buluç, A., Gilbert, J., Mattson, T., and Meyerhenke, H. (2015). Graphs, Matrices, and the GraphBLAS: Seven Good Reasons. Procedia Computer Science, 51, 2453–2462. [https://doi.org/10.1016/j.procs.2015.05.353](https://doi.org/10.1016/j.procs.2015.05.353)

The paper shows that BFS is a sparse matrix vector product, and it gives no parallel BFS kernel of its own.

## Prior work

| Work | Topic | Status |
|---|---|---|
| Beamer, Asanović and Patterson (2012) | Direction optimizing BFS, the push and pull switch | TO VERIFY |
| Yang, Buluç and Owens | Push and pull BFS in a GraphBLAS setting | TO VERIFY |
| SuiteSparse:GraphBLAS | Public implementation | We do not reuse its code |
| LAGraph | Public implementation | We do not reuse its code |

We name SuiteSparse:GraphBLAS and LAGraph because they exist. We do not use GraphBLAS libraries. Their links and licenses are TO VERIFY.

## Our contribution

The switch between push and pull is prior work, so the idea is not ours. Our contribution has three parts.

| Part | What we do | Result |
|---|---|---|
| OpenMP design | Push, pull and the switch on CSR and CSC arrays | Described in Section 4 of the proposal in `docs/proposal_draft.docx` |
| Scheduling study | Static against dynamic OpenMP scheduling on graphs with skewed degrees | TODO(Saleh): results of the schedule study |
| Threshold tuning | Tuning of alpha and beta on our own graphs | TODO(Abdul): results of the threshold tuning |

## Repository structure

```
parallel-bfs-spmv/
|-- README.md                 exists: this file
|-- docs/
|   |-- PROJECT_CONTEXT.md    exists: project rules, scope and ownership
|   |-- proposal_draft.docx   exists: the proposal draft
|   `-- slides_draft.pptx     exists: the draft slides for the defense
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
|   `-- graph6.txt            planned: the 6 vertex test graph
`-- results/                  planned: raw timing output and graph sizes from our own runs
```

The final proposal PDF and the final slides are planned for `docs/`.

## Team and ownership

| Member | Source files | Other work | Proposal sections |
|---|---|---|---|
| Abdul Rauf | `common.h`, `graph.cpp`, `baseline.cpp`, `push.cpp` | Random graph generator in `scripts/`, correctness tests on small and random graphs, switch threshold tuning | Sections 1 to 4 |
| Saleh Mubashar | `oracle.cpp`, `pull.cpp`, `direction_switch.cpp`, `timer.cpp`, `main.cpp` | Power law graph generator in `scripts/`, timing harness and bandwidth measurement, static against dynamic schedule study | Sections 5 and 6 |

Both members review every part of the project. Both must be able to explain every section and every part of the code. A change to `src/common.h` needs agreement from both members.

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

TODO(Abdul): input file format and expected output.

## The 6 vertex test graph

`data/graph6.txt` is a small directed graph that we can check by hand. It has 6 vertices, numbered 0 to 5, and the source vertex is 0. TODO(Abdul): add `data/graph6.txt` and describe its file format.

| From | To |
|---|---|
| 0 | 1 |
| 0 | 2 |
| 1 | 3 |
| 2 | 3 |
| 3 | 4 |
| 4 | 5 |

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

Prior work, both TO VERIFY: Beamer, Asanović and Patterson (2012), direction optimizing BFS. Yang, Buluç and Owens, push and pull BFS in a GraphBLAS setting.

Existing code: SuiteSparse:GraphBLAS and LAGraph are named, and we do not reuse their code.

Datasets: generated graphs from our own generators in `scripts/`.

TODO(Abdul): AI-use disclosure, per the course guide, Section 12.

## License

TODO(Abdul): choose a license

## Acknowledgments

We thank our course instructor for the project guide and the approved paper list. This project was built by Abdul Rauf and Saleh Mubashar, group Vector.
