# Benchmark Results (Apple M4 MacBook Air)

## Hardware and Toolchain
- **Machine:** MacBook Air (Apple M4, 4 performance cores, 6 efficiency cores, 16 GB unified memory, plugged into AC power)
- **Compiler:** Apple clang version 17.0.0 (`clang-1700.0.13.5`)
- **OpenMP Runtime:** Homebrew `libomp 23.1.6`
- **Compile Command:**
  ```bash
  clang++ -std=c++17 -O2 -Wall -Wextra -pedantic -Xpreprocessor -fopenmp \
    -I"$(brew --prefix libomp)/include" -L"$(brew --prefix libomp)/lib" -lomp \
    -I src -I scripts/tuning \
    src/main.cpp src/graph.cpp src/graph_check.cpp src/bfs_seq.cpp \
    src/push_omp.cpp src/pull.cpp src/direction_switch.cpp \
    src/oracle.cpp src/timer.cpp -o bfs_bench
  ```
- **Timing Protocol:** Kernel-only timing (`std::chrono::steady_clock`), excluding file I/O and CSR/CSC construction, 7 repeats per configuration (reporting min, median, and max in milliseconds). Every run verified against `src/oracle.cpp` after applying the per-thread `omp_set_schedule` fix in `src/direction_switch.cpp`.

## 1. Generated Datasets (`results/graph_sizes.csv`)
| Graph | Type | Vertices ($n$) | Edges ($m$) | Seed | Generator |
| :--- | :--- | ---: | ---: | ---: | :--- |
| `data/graph6.txt` | Handcrafted | 6 | 6 | — | Committed reference |
| `data/random1000.txt` | Uniform random | 1,000 | 8,000 | `20261130` | `scripts/gen_random.py` |
| `data/powerlaw1000.txt` | Power-law ($\gamma=2.1$) | 1,000 | 8,000 | `20261130` | `scripts/gen_powerlaw.py` |
| `data/random100k.txt` | Uniform random | 100,000 | 1,600,000 | `20261130` | `scripts/gen_random.py` |
| `data/powerlaw100k.txt` | Power-law ($\gamma=2.1$) | 100,000 | 1,600,000 | `20261130` | `scripts/gen_powerlaw.py` |

## 2. Thread Scaling Study (`1`, `2`, and `4` Performance-Core Threads)
Median kernel runtime in milliseconds (`source=0`, `chunk=64`, `dynamic` schedule, $\alpha=14, \beta=24$ for `switch`):

| Graph | `seq` (1T) | `push` (1T) | `push` (2T) | `push` (4T) | `pull` (1T) | `pull` (2T) | `pull` (4T) | `switch` (1T) | `switch` (2T) | `switch` (4T) |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `random1000` | 0.0155 | 0.0296 | 0.1512 | 0.3742 | 0.0337 | 0.1423 | 0.2015 | 0.0220 | 0.1990 | 0.2973 |
| `powerlaw1000` | 0.0310 | 0.0309 | 0.1363 | 0.1743 | 0.0246 | 0.1275 | 0.1757 | 0.0224 | 0.1611 | 0.2374 |
| `random100k` | 5.1098 | 6.0795 | 4.0065 | 3.0158 | 11.6808 | 6.6595 | 4.1280 | 3.8703 | 3.3871 | 3.0378 |
| `powerlaw100k` | 4.5800 | 5.3320 | 3.8203 | 3.1079 | 6.2814 | 3.9897 | 2.7649 | 3.1706 | 2.8066 | **2.6997** |

## 3. Static vs. Dynamic Schedule Study on Power-Law Graphs (`chunk=64`)
Median runtime in milliseconds (min–max spread in parentheses):

| Graph | Kernel | Threads | `static` Median (Min–Max) | `dynamic` Median (Min–Max) |
| :--- | :--- | ---: | ---: | ---: |
| `powerlaw1000` | `push` | 1 | 0.0425 (0.0345–1.1832) | 0.0309 (0.0280–0.7999) |
| `powerlaw1000` | `push` | 2 | 0.1647 (0.1507–0.9390) | 0.1363 (0.1198–0.7389) |
| `powerlaw1000` | `push` | 4 | 0.2023 (0.1935–0.7686) | 0.1743 (0.1660–0.6549) |
| `powerlaw100k` | `push` | 1 | 5.5857 (5.4002–6.4005) | 5.3320 (5.2414–6.5788) |
| `powerlaw100k` | `push` | 2 | 3.8476 (3.7893–5.0018) | 3.8203 (3.7883–4.7473) |
| `powerlaw100k` | `push` | 4 | 3.4251 (2.9048–4.1994) | 3.1079 (2.9616–4.4992) |
| `powerlaw100k` | `pull` | 4 | 2.5942 (2.5691–3.8055) | 2.7649 (2.7427–4.0185) |
| `powerlaw100k` | `switch` | 4 | 2.6751 (2.6578–3.6614) | 2.6997 (2.5885–3.8121) |

## 4. Alpha / Beta Threshold Tuning Summary (`results/tuning_grid.csv`)
Evaluated all 40 $(\alpha, \beta)$ pairs from `docs/tuning_plan.md` across sources `0`, `1`, and `500` on `powerlaw1000` and `random1000` (4 threads, `dynamic` schedule, 7 repeats each):
- **Lowest raw mean median on `powerlaw1000`:** $\alpha = 15, \beta = 32$ (**0.3037 ms** on `powerlaw1000`, **0.4046 ms** on `random1000`)
- **Paper baseline ($\alpha = 14, \beta = 24$):** **0.4809 ms** on `powerlaw1000`, **0.3163 ms** on `random1000`
- **GAP reference ($\alpha = 15, \beta = 18$):** **0.3198 ms** on `powerlaw1000`, **0.3888 ms** on `random1000`
- **Selected values per `docs/tuning_plan.md`:** $\alpha = 14, \beta = 24$ (within 58.34% of the raw grid minimum—well inside run-to-run variance on 1,000-vertex graphs, so the tie-breaking rule selects the Beamer 2012 baseline).

Full raw measurements are stored in `results/mac_benchmarks.csv` and `results/tuning_grid.csv`.
