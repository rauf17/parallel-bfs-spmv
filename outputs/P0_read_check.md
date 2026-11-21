# P0 Read Check: Paper 11 (GraphBLAS)

Run on 21 November 2026 against the files in source/. All four source files were read in full as text. Figures in the paper PDF are images, so only their captions and axis labels could be read, not the plotted values.

## 1. Paper title and page count

Title: "Graphs, Matrices, and the GraphBLAS: Seven Good Reasons"
Authors: Kepner, Bader, Buluç, Gilbert, Mattson, Meyerhenke. Procedia Computer Science, vol. 51, 2015, pp. 2453 to 2462 (ICCS 2015). DOI 10.1016/j.procs.2015.05.353 (printed on PDF page 1).

The PDF has 10 pages. Pages 9 and 10 are the reference list, so the body is 8 pages.

The PDF page numbers and the printed journal page numbers are different. This matters for every citation:

| PDF page | Printed page | Contents |
|---|---|---|
| 1 | 2453 | Abstract, start of Section 1 Introduction |
| 2 | 2454 | Introduction continued, start of Section 2 GraphBLAS Standard |
| 3 | 2455 | BFS and matrix multiply duality, Figure 1, Section 2.1 Adjacency Matrix |
| 4 | 2456 | 2.2 Incidence Matrix, 2.3 Operations, start of 2.4 Composable Operations |
| 5 | 2457 | 2.4 continued (commutativity, associativity, distributivity) |
| 6 | 2458 | 2.4 end (matrix multiply associativity), Section 3, 3.1 Software Complexity, 3.2 Data Complexity |
| 7 | 2459 | 3.3 Security, 3.4 Mathematical Complexity ("~50x less effort"), 3.5 Theoretical Analysis, 3.6 Serial Performance |
| 8 | 2460 | 3.7 Parallel Performance, Figure 2, start of Section 4 Summary |
| 9 | 2461 | Summary end, References |
| 10 | 2462 | References continued |

## 2. Catalogue entry 11 (Papers_List.xlsx, sheet "50 Papers List")

- No.: 11
- Title: Graphs, Matrices, and the GraphBLAS: Seven Good Reasons
- Implementation scope: "Implement one BFS step or PageRank iteration using CSR arrays and explain the equivalent sparse linear algebra operation."
- Notes: "Push/pull BFS or PageRank; no distributed production framework needed."
- Link: https://www.sciencedirect.com/science/article/pii/S1877050915011618

## 3. Milestone 2 deadline and marks (guide)

- Deadline: the guide's schedule (Section 6) gives 23 Nov 2026 for Milestone 2, the proposal submission. The guide gives no time of day. The 11:50 AM time comes from 00_READ_ME_FIRST.md and the team has confirmed it.
- Section 11.1 marks, 30 in total:
  - Understanding of the paper in detail: 10
  - Scope, challenge, and complexity justification: 10
  - Proposal, implementation plan, and attribution: 5
  - Presentation: 5 ("Present and defend within 5 minutes")
- Milestone 2 is 30% of the project and the final submission (due 4 Dec 2026) is 70%.

## 4. Conflicts and issues found (listed, not resolved)

### A. Between the context brief or kit and the guide

1. **Defense length.** Guide Section 11.1 says the presentation is "within 5 minutes". The README says the schedule post says 10 minutes. The team has decided on 10 minutes. P7 Task B was written for 5 minutes (6 slides at about 40 seconds each) and must be changed.
2. **A more recent paper already does our contribution.** Guide page 1 says: if the proposed approach "has already been implemented in a more recent paper, you must identify and discuss that paper, which will serve as your baseline for comparison." Switching between push and pull (direction optimizing BFS) is published work. Beamer, Asanović and Patterson (SC 2012) is the usual reference. There is also GraphBLAS specific push/pull work, for example Yang, Buluç and Owens (2018). Neither appears in the paper's reference list, so both are TO VERIFY. The brief presents the direction switch as "our" contribution. The proposal must instead name the prior work and say what is ours, for example the OpenMP design, the schedule study and the tuning on our own graphs.
3. **Existing code repositories.** Guide Sections 8 and 12 require us to identify and acknowledge an existing repository for the paper if one exists. Public GraphBLAS implementations exist, for example SuiteSparse:GraphBLAS and LAGraph, which includes a push/pull BFS (TO VERIFY). P6 currently says "none identified yet". The brief excludes using the library, which is fine, but the proposal still has to acknowledge these and say we do not reuse their code.
4. **Project length.** P2 asks us to justify the task "for a 6-week course project". The guide's project window is 13 November to 4 December 2026, about 3 weeks, and only about 11 days remain after the proposal. P2 should say this instead.
5. **Rubric numbering.** P4, P5 and P6 call themselves "criterion 5 part 1, 2, 3", but Section 11.1 has only four criteria. Their content belongs to criterion 3 (Proposal, implementation plan, and attribution, 5 marks). P3 is labelled "criterion 3", which is correct. This only affects labels, not content.
6. **ZIP name format.** The README says GroupName_Section_PaperNo.zip (for us, Vector_B_P11.zip). Guide Section 13 gives PDC_SECTION_GroupXX.zip, but that example is for the final package. Check the exact format in the Milestone 2 post.
7. **Milestone 2 post not in the kit.** P7 asks us to check against "points 1 to 6 of the post", but that post is not in source/, so this cannot be checked here.
8. **Scope is wider than the catalogue.** The catalogue asks for one BFS step or one PageRank iteration. The brief does a full level synchronous BFS with push, pull and a direction switch. This is a superset rather than a contradiction, and the catalogue notes mention "Push/pull BFS". The guide rewards harder tasks (Section 11.2, evaluation principle), but P2 should justify going beyond one step.
9. **Thread count and expected speedup (hardware).** The team laptop (checked on this machine) has an Intel Core i7-6600U: 2 physical cores, 4 hardware threads, 15.9 GB RAM. Useful thread counts are 1, 2 and 4, not 8 as P5 suggests. Speedup beyond 2 on physical cores is unlikely, and the memory bound kernel may stay below that. The guide says modest speedup is acceptable if explained (Section 10).
   Team decision after this check: Saleh's Mac is the benchmark machine and this laptop is used for debugging and correctness only. The Mac specs are recorded in the context brief once known. The point about limited cores and speedup below 2 still applies and goes into P2 and P5.

### B. Between the context brief and the paper

10. **Page citation convention.** The brief cites PDF pages (p. 3, p. 7, p. 8), and those are correct as PDF pages. The paper itself prints pages 2453 to 2462. We must pick one convention and say which in the proposal. Printed pages are the standard choice for a journal citation; PDF pages are easier for the marker to find. Mapping: PDF page n = printed page 2452 + n.
11. **"Four core operations".** The brief lists four, merging element wise add and multiply. The paper (PDF p. 4) says "four core operations" but then names five items: Sparse, Find, element wise addition, element wise multiplication (both labelled SpEWiseX), and SpGEMM. It then says six more can be built, giving ten in total, but the list that follows has nine names. This is a small inconsistency in the paper itself and could go in the critical review.
12. **"Semiring".** The brief says "matrix product over user defined semirings". The paper never uses the word semiring. It says the scalar addition and multiplication are "user definable" (PDF p. 4 and p. 5). Calling this a semiring is standard and correct, but it is our wording, not the paper's.
13. **Transpose in Figure 1.** The brief says the operation is A transpose times x. The Figure 1 drawing is labelled with A transpose and x (PDF p. 3), but the caption only says "the adjacency matrix" times the vector. This agrees with the brief: with A(v1,v2) = 1 for an edge from v1 to v2 (PDF p. 3), out neighbours come from the transpose.
14. **Figure reference error in Section 3.6.** The paper (PDF p. 7) points to Figure 1 for the dense versus sparse performance gap, but Figure 1 is the duality picture and the paper has no such plot. Useful for the critical review.
15. **"~50x less effort" source.** PDF p. 7 attributes this to "Kepner et al, 2011", but no such entry is in the reference list. The closest entries are Kepner and Gilbert (2011), the SIAM book, and Kepner et al (2012), D4M. The claim cannot be checked from this paper. Relevant to P1 point 5 and to P6.
16. **Figure 2 is borrowed evidence.** The brief is right that the paper has no benchmark of its own. Figure 2 (PDF p. 8) is taken from Buluç and Gilbert (2012). It shows multi source weighted BFS, done as sparse matrix times sparse matrix, on a Cray with a power law graph (Scale 24, about 16 million vertices and 268 million edges), reaching a speedup of 20. It is not single source BFS and not shared memory, so it says little directly about our OpenMP setting.
17. **P to the power 1/2.** The brief's wording matches PDF p. 8: efficiency decreases as P grows, "by a factor of P^1/2". That result is for distributed memory, from Buluç and Gilbert (2012). Using it for a 2 core laptop needs care.

### C. Checked and consistent

- Paper title, authors, venue, volume, pages and DOI in the brief match PDF p. 1.
- Adjacency matrix definition (Section 2.1, PDF p. 3), incidence matrix (Section 2.2, PDF p. 4), composability (Section 2.4, PDF pp. 4 to 6), memory bound and DGEMM above 80% of peak (Section 3.6, PDF p. 7): all as the brief states.
- The paper also notes (PDF p. 7) that the only roofline analysis it knows of for a graph computation is BFS using sparse matrix algebra (Lugowski et al, 2014). This directly supports our memory bound framing.
- How_to_read_a_CS_research_paper.pdf has Section 2 "Evaluation" with the three questions P1 relies on: is the problem significant, are the contributions significant, are the claims valid.
- Excluding MPI and SIMD does not break the guide's rules. Section 7 asks for at least one meaningful parallel version using a suitable course concept, and OpenMP qualifies.

## Nothing unreadable

All files opened. The only limit is that the plotted data in Figures 1 and 2 is in images, so only their labels and captions were read.
