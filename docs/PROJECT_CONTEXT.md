# Project Context: Parallel BFS as Sparse Matrix-Vector Products

This file is the starting point for every contributor. Give it to your AI assistant at the start of any session so it knows the project decisions, your part and the rules.

## What the project is

We study breadth-first search (BFS) on unweighted directed graphs stored in compressed sparse row (CSR) form. BFS is written as repeated sparse matrix-vector products over the Boolean operations OR and AND. We build a sequential baseline, an OpenMP push kernel, an OpenMP pull kernel and a direction switch between them, then measure speedup and efficiency on a shared memory machine.

Base paper: Kepner, J., Bader, D., Buluç, A., Gilbert, J., Mattson, T., and Meyerhenke, H. (2015). Graphs, Matrices, and the GraphBLAS: Seven Good Reasons. Procedia Computer Science, 51, 2453–2462. https://doi.org/10.1016/j.procs.2015.05.353

The paper argues that BFS is a matrix-vector product and that graph kernels are memory bound. It gives no parallel BFS kernel of its own.

## Course and deadline

This is the CS3006 Parallel and Distributed Computing project, Milestone 2 (project proposal). Due Monday 23 November 2026, 11:50 AM. The final submission is due 4 December 2026.

## Team and ownership

| Member | Owns |
|---|---|
| Abdul Rauf | Proposal sections 1 to 4. Edge list reader, CSR and CSC builder, sequential push baseline, random graph generator, OpenMP push kernel with per-thread buffers and atomics, correctness tests on small and random graphs, switch threshold tuning |
| Saleh Mubashar | Proposal sections 5 and 6. Queue-based BFS oracle and level checker, OpenMP pull kernel with frontier bitmap, direction switch with reductions for m_f, m_u and n_f, power-law graph generator, timing harness and bandwidth measurement, static vs dynamic schedule study |

Both members must be able to explain every section and every part of the code at the defense. Splitting the work does not mean only knowing your own part.

## Fixed scope (do not change without the whole team agreeing)

- Input: unweighted directed graph, read from a text edge list, stored in CSR (row_ptr of length n + 1, col_idx of length m). The transpose is stored in CSC for pull.
- Baseline: sequential, level-synchronous, single source BFS as Boolean SpMV. A queue-based BFS is the correctness oracle.
- Parallel version: OpenMP. Push uses vertex decomposition and an atomic test-and-set on visited. Pull needs no atomics. Per-thread next-frontier buffers are merged with a prefix sum.
- Switch: start in push, switch to pull when m_f > m_u / alpha, switch back when n_f < n / beta. Start from alpha = 14 and beta = 24 (TO VERIFY) and tune on our own graphs.
- Excluded: GraphBLAS libraries, weighted graphs, PageRank, MPI, GPU, OpenCL, SIMD intrinsics, edge-based decomposition, multisource BFS, distributed memory.
- Test graphs: a hand-checkable 6-vertex graph, random graphs and power-law graphs. Sizes are recorded after generation.

## Prior work (must be cited, all TO VERIFY until checked in a library database)

- Beamer, Asanović and Patterson (2012): direction-optimizing BFS, the push/pull switch.
- Yang, Buluç and Owens: push and pull BFS in a GraphBLAS setting.
- SuiteSparse:GraphBLAS and LAGraph: public implementations. We name them and do not reuse their code.

Our contribution is the OpenMP design of push, pull and the switch on CSR and CSC arrays, the static vs dynamic scheduling study on skewed graphs, and the threshold tuning on our own graphs.

## Hardware

- Benchmark machine (final timings only): Saleh's MacBook Air with Apple M4, 10 cores (4 performance, 6 efficiency), 16 GB RAM, macOS 26.5.2. Main results use 1, 2 and 4 threads, performance cores only. Keep the laptop plugged in. The Air has no fan, so long runs throttle; leave pauses between runs and report the variance.
- Debugging and correctness only: Abdul's Windows laptop, Intel i7-6600U, 2 cores, 4 threads, 16 GB RAM, MinGW GCC.
- OpenMP on the Mac: Apple's default clang has no OpenMP. Install it with `brew install libomp` and compile with `clang -Xpreprocessor -fopenmp -I"$(brew --prefix libomp)/include" -L"$(brew --prefix libomp)/lib" -lomp`. A test program should print one line per thread.

## Working rules

- Commits: small, clean, one logical change per commit. Plain English subject line in the imperative mood, under 72 characters. No Co-Authored-By line and no mention of AI in any commit message.
- Never rewrite or amend a pushed commit.
- Do not commit executables, object files, the source/ folder, zip files or .env files.
- Data: only the 6-vertex hand-checkable test graph is committed, as data/graph6.txt. Generated graphs (random and power-law) stay out of git. Rebuild them with the generators in scripts/, using the seed written in the run script so both members get the same graph, and record each graph's vertex and edge counts in results/.
- Every timing number must come from our own runs on the benchmark machine. Do not copy numbers from the paper or from any repository.
- Keep prose in plain black text. American spelling. No hyphens joining words in prose.
- If you use an AI assistant to write code or text, disclose it in the report (guide, Section 12), keep the prompts you used, and be able to explain every line you submit.
- Do not remove another member's text. If something in a section is wrong, edit it and say why in the commit message.

## Files

- README.md: project overview, team and contributions
- docs/PROJECT_CONTEXT.md: this file
- docs/milestone2/report.docx and docs/milestone2/proposal.pdf: the Milestone 2 proposal
- docs/final/Vector_B_11_Presentation.pptx and .pdf: the final slides (the Milestone 2 slides are in docs/milestone2/)
- docs/milestone2/script.txt: the defense speaker script
- src/ (later): the code, one owner per file. A change to common.h needs agreement from both members.
  - common.h: shared types and function declarations (graph arrays, frontier list and bitmap, kernel signatures). Owner: Abdul Rauf
  - graph.cpp: edge list reader and CSR and CSC builder. Owner: Abdul Rauf
  - baseline.cpp: sequential Boolean SpMV BFS. Owner: Abdul Rauf
  - push.cpp: OpenMP push kernel with per-thread buffers and atomics. Owner: Abdul Rauf
  - oracle.cpp: queue-based BFS and level array checker. Owner: Saleh Mubashar
  - pull.cpp: OpenMP pull kernel with frontier bitmap. Owner: Saleh Mubashar
  - direction_switch.cpp: the switch, the reductions and list and bitmap conversion. Owner: Saleh Mubashar
  - timer.cpp: timing harness, kernel only, median of runs. Owner: Saleh Mubashar
  - main.cpp: command line options, loading, running each mode and printing results. Owner: Saleh Mubashar
- data/ (later): the committed 6-vertex test graph. Generated graphs are written here but ignored by git, using these .gitignore lines:
  - `data/*`
  - `!data/graph6.txt`
- scripts/, results/ (later): graph generators (random: Abdul Rauf, power-law: Saleh Mubashar), run scripts and measured output

## First steps for a new contributor

1. Read this file and README.md.
2. Read the proposal sections that you must be able to explain. Your sections are the first ones to read in full.
3. Set up OpenMP on your machine and run the test program.
4. Write your code in the files you own, following the fixed scope above. Do not change the scope without agreement.
5. Ask the other member before changing a shared interface, such as the CSR file format or the frontier data structure.
