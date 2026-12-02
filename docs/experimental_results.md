# FIFO and Priority LPT comparison

## Reproduction

```sh
c++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude src/scheduler.cpp tools/scheduling_benchmark.cpp -o /tmp/cts-scheduling-benchmark
/tmp/cts-scheduling-benchmark
```

This standalone command independently verifies each schedule. In the
integrated checkout, include `src/evaluation.cpp` in the compile command
and add `-DUSE_SHARED_EVALUATOR` to use the shared evaluator instead.

The generator resets MT19937 to seed 7205 for each size. It samples
durations 10–200, CPU 1–4, and memory 1–8 using modulo reduction. After
the first eight tasks, each task has a 75% chance of depending on one
earlier task, so cycles cannot occur. The four fixed servers have (CPU,
memory) capacities (8,16), (4,12), (6,10), and (12,24), in that order.

Apple M4 Pro, macOS 27.2.1, Apple clang 21.0.0 targeting arm64, and the
flags above were used. Each size had two warmups and 30 measured runs per
policy, alternating which policy ran first. Scheduler steady-clock timing
includes preflight and event processing and excludes generation,
verification, parsing, and printing. Every warmup and measured schedule
passed the shared evaluator linked from the input/graph branch.

## Measured results using the shared evaluator

| Tasks | Policy | Mean runtime (µs) | Sample SD (µs) | Makespan (simulated units) |
| ---: | :--- | ---: | ---: | ---: |
| 500 | FIFO | 11.47 | 1.55 | 5,692 |
| 500 | LPT | 19.56 | 2.25 | 5,717 |
| 2,500 | FIFO | 115.24 | 42.57 | 26,616 |
| 2,500 | LPT | 281.05 | 75.65 | 26,605 |
| 10,000 | FIFO | 645.73 | 19.50 | 107,099 |
| 10,000 | LPT | 1,528.30 | 25.58 | 107,609 |

FIFO required less scheduling time at all three sizes, consistent with the
extra heap work LPT can incur. LPT had a shorter makespan at 2,500 tasks
by 11 units. FIFO had a shorter makespan at 500 and 10,000 tasks. Both
heuristics can leave capacity idle due to head blocking. These observations
cover one synthetic workload family and one machine, and provide no
guarantee for either heuristic on other workflows. The 2,500-task timings
show substantial run-to-run variation. Memory use was not measured.
