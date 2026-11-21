# parallel-bfs-spmv

Parallel breadth-first search expressed as sparse matrix-vector products on compressed sparse row graphs, with an OpenMP push kernel, a pull kernel and a direction switch.

## Base paper

Kepner, J., Bader, D., Buluç, A., Gilbert, J., Mattson, T., and Meyerhenke, H. (2015). Graphs, Matrices, and the GraphBLAS: Seven Good Reasons. Procedia Computer Science, 51, 2453–2462. https://doi.org/10.1016/j.procs.2015.05.353

## Status

Project proposal in progress. No implementation committed yet.

## Team

| Member | Contributions |
|---|---|
| Abdul Rauf | Proposal drafting (paper understanding, scope, contribution, implementation plan). Edge list reader, CSR and CSC builder, sequential push baseline, random graph generator, OpenMP push kernel with per-thread buffers and atomics, correctness tests on small and random graphs, switch threshold tuning |
| Saleh Mubashar | Evaluation plan and references. Queue-based BFS oracle and level checker, OpenMP pull kernel with frontier bitmap, direction switch with reductions, power-law graph generator, timing harness and bandwidth measurement on the benchmark machine, static vs dynamic schedule study |

Both members review every part of the project.
