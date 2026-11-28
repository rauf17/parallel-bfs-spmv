# Threshold tuning plan for alpha and beta

Written 28 November 2026, before any tuning run. No value has been chosen. The numbers below are the grid to test, not chosen values.

## What is tuned
The direction switch uses two constants. The kernel changes from push to pull when m_f > m_u / alpha, and changes from pull back to push when n_f < n / beta. Here m_f is the number of edges out of the current frontier, m_u is the number of edges out of vertices not yet visited, n_f is the number of vertices in the frontier and n is the number of vertices. The 2012 paper uses alpha 14 and beta 24. The GAP code uses alpha 15 and beta 18. Both pairs are in the grid and both will be reported.

## Grid
- alpha: 8, 10, 12, 14, 15, 18, 20, 24
- beta: 12, 18, 24, 32, 48
- That is 40 settings.

## Graphs
- random1000 and powerlaw1000 (1000 vertices, 8000 edges), each from sources 0, 1 and 500.
- The path of 1,000,000 vertices is a correctness case only. It is not used for tuning.

## Machine, threads and schedule
- Timing runs use the benchmark Mac only, with 1, 2 and 4 threads on the performance cores. The laptop has 2 cores and is used for correctness only.
- Both the static and the dynamic schedule are run.

## Repeats
- At least 5 repeats for each timed point.
- 10 repeats for each correctness check.
- Timing covers the kernel only, not loading or building the graph.

## Rule for choosing values
- Choose the setting with the lowest median kernel time on the power law graph. Report the random graph alongside it.
- Break a tie toward the paper's alpha 14 and beta 24.
- No value is chosen before the Mac runs. A value is called tuned only after this rule has been applied to measured results.

## What the switch is measured against
The switch decision is measured against the push kernel alone. The per level counts (m_f, m_u, n_f, n) come from running push, so the decision for every grid setting can be replayed from one push run per graph and source. The pull kernel is Saleh Mubashar's, and the end to end timing of the switch waits for it.

## Status
- Planned: the decision stub and the per level count harness (Abdul Rauf).
- Planned: the pull kernel, the switch inside the kernel, the timer and the Mac runs (Saleh Mubashar).
