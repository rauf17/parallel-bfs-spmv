# Context Brief: Paper 11 and Our Fixed Scope

Give this file to Claude Pro first. Every later output must match it.

## Team
- Group name: Vector
- Abdul Rauf, 23I-0591, Section B
- Saleh Mubashar, 23I-0724, Section B
- Institutional emails: i230591@isb.nu.edu.pk (Abdul Rauf), i230724@isb.nu.edu.pk (Saleh Mubashar)
- Nominated contact: Saleh Mubashar (23I-0724). He submitted the original group form.
- Section: B (both members). Cross-section groups are allowed only in Sections B and C.
- Defense length: 10 minutes (team decision; the guide, section 11.1, says 5 minutes)
- ZIP name: Vector_B_P11.zip (check against the Milestone 2 post)

## Paper
- Title: Graphs, Matrices, and the GraphBLAS: Seven Good Reasons
- Authors: Kepner, Bader, Buluc, Gilbert, Mattson, Meyerhenke
- Venue: ICCS 2015, Procedia Computer Science vol. 51, pp. 2453 to 2462. DOI 10.1016/j.procs.2015.05.353
- Catalogue entry 11 suggests: implement one BFS step or PageRank iteration on CSR arrays and explain the equivalent sparse linear algebra operation.

## Core facts from the paper (verify page numbers in the PDF)
- Graph BFS and matrix-vector multiply are dual operations (p. 2 to 3, Figure 1). Starting at a vertex and traversing its edges equals multiplying the adjacency matrix transpose by a vector with one nonzero.
- Adjacency matrix A: A(v1,v2)=1 means an edge from v1 to v2 (p. 3, section 2.1). Incidence matrix E (section 2.2) covers multigraphs and hypergraphs.
- Core operations: build from triples, extract triples, element-wise add, element-wise multiply, and matrix product with user-definable addition and multiplication (p. 4, section 2.3). The paper says "four core operations" but names five; "semiring" is our term, not the paper's.
- Composability: closure, associativity, distributivity, commutativity (pp. 4 to 6, section 2.4).
- Sparse/graph kernels are memory bound. DGEMM can reach over 80% of peak flops, while sparse kernels rarely use 80% of memory bandwidth (p. 7, section 3.6). This is the motivation for our work.
- Parallel efficiency of graph algorithms falls as processors grow, roughly by a factor of P^(1/2) (p. 8, section 3.7).
- The paper argues for a standard set of primitives (GraphBLAS). It is a position and survey paper. It contains no new algorithm and no benchmark of our kind.

## Our fixed scope (do not change without the whole team agreeing)
Baseline and contribution:
1. Graph input: unweighted directed graph in CSR (row pointers, column indices). Build CSC or the transpose for the pull step. Input from a text edge list.
2. Baseline (sequential, reference): level-synchronous BFS written as sparse matrix-vector products over the Boolean semiring (OR, AND). Push form = y = A^T x. Use a visited mask and an explicit frontier vector. Also keep a standard queue-based BFS as the oracle for correctness.
3. Parallel version (OpenMP): parallelize the push step with a per-thread next-frontier buffer and an atomic test-and-set on the visited array. Parallelize the pull step over unvisited rows with no atomics, since each row writes only itself.
4. Proposed contribution: direction-optimizing BFS (switching between push and pull) is prior work, not ours: Beamer et al. (2012) and Yang, Buluc and Owens, both TO VERIFY against a library database. Our contribution is the OpenMP design of push, pull and the switch, a static vs dynamic OpenMP schedule study on skewed-degree graphs, and tuning the switch threshold on our own graphs.
5. Excluded: GraphBLAS library use, weighted SSSP, PageRank, MPI, SIMD intrinsics, OpenCL, distributed partitioning, GPU, the full GraphBLAS API, and the paper's security/encryption section.

Why this is technically meaningful (for section 2 of the proposal):
- Frontier size changes by orders of magnitude within one BFS. Load balance is hard on power-law graphs because a few hub vertices hold most edges.
- Push needs atomics on the next frontier, which causes contention. Pull reads more edges but avoids writes.
- The mapping from semiring SpMV to the actual memory access pattern (irregular gathers) is where the paper's claim about memory bandwidth is tested.

Hardware and tools:
- Benchmark machine (all reported timings): Saleh's Mac. [FILL IN: chip, performance and efficiency cores, RAM, macOS version, compiler and version, OpenMP setup]
- Apple's default clang has no OpenMP support, so the exact compiler and libomp setup must be recorded. Record the number of performance cores used; thread counts above that can distort results.
- The benchmark machine has limited cores, so speedup is expected to stay below 2. This is reported as a limitation.
- Debug and correctness machine (no reported timings): Abdul's laptop, Intel Core i7-6600U, 2 cores, 4 threads, 16 GB RAM, Windows, MinGW GCC 15.2.

Test graphs: a hand-checkable 6-vertex graph (6 vertices; edge list fixed in the evaluation plan), one random graph (Erdos-Renyi style), one power-law generated graph. Sizes of the random and power-law graphs: [FILL IN after generation].

## Decisions after the P0 read check
- Page numbers: cite PDF page numbers (p. 1 to p. 10) throughout and say so in section 1. The reference section gives the printed-page mapping: PDF page n is printed page 2452 + n (pages 2453 to 2462).
- Existing code: name SuiteSparse:GraphBLAS and LAGraph in the references and state that we do not reuse their code. Links and licences TO VERIFY.
- Project window: about 3 weeks (13 November to 4 December 2026), not 6 weeks.
- Defense: 10 minutes, about 9 slides.
