# FIFO and Priority LPT Comparison

## Reproduction

From the repository root, run:

```sh
make benchmark
```

The Makefile builds the benchmark with C++17, `-O2`, `-Wall`, `-Wextra`, and
`-Wpedantic`. It links `src/evaluation.cpp` and defines `USE_SHARED_EVALUATOR`, so every
warmup and measured schedule is checked by the same independent evaluator used by the
application.

## Dataset generation

The benchmark generator resets MT19937 to seed 7205 for each input size. It samples task
durations from 10–200, CPU requirements from 1–4, and memory requirements from 1–8. After
the first eight tasks, each task has a 75% chance of depending on one earlier task. This
produces an acyclic graph. Both algorithms receive the same generated tasks, graph, and
four fixed servers with CPU/memory capacities `(8,16)`, `(4,12)`, `(6,10)`, and `(12,24)`.

## Measurement conditions

- Hardware: Apple M2 with 8 CPU cores and 16 GB memory
- Operating system: macOS 26.3 on arm64
- Compiler: Apple Clang 17.0.0 (`clang-1700.6.4.2`)
- Compiler settings: C++17 and `-O2 -Wall -Wextra -Wpedantic`
- Input sizes: 500, 2,500, and 10,000 tasks
- Warmups: 2 per algorithm and input size
- Measured runs: 30 per algorithm and input size
- Clock: `std::chrono::steady_clock`
- Included in timing: scheduler preflight and event processing
- Excluded from timing: generation, evaluation, CSV parsing, and printing

The benchmark alternates which algorithm runs first. It reports the arithmetic mean and
sample standard deviation of scheduling time. Makespan is the simulated completion time
and is the additional solution-quality measure.

## Measured results

| Tasks | Algorithm | Mean runtime (µs) | Sample SD (µs) | Makespan (simulated units) |
| ---: | :--- | ---: | ---: | ---: |
| 500 | FIFO | 37.46 | 10.92 | 5,692 |
| 500 | LPT | 72.27 | 16.61 | 5,717 |
| 2,500 | FIFO | 218.72 | 29.23 | 26,616 |
| 2,500 | LPT | 443.54 | 43.14 | 26,605 |
| 10,000 | FIFO | 635.40 | 35.67 | 107,099 |
| 10,000 | LPT | 1,467.88 | 78.67 | 107,609 |

These are measured observations from the final integrated checkout, not theoretical
guarantees. FIFO used less scheduling time at all three sizes. This agrees with the
expectation that LPT performs additional ready-heap operations. LPT improved makespan by
11 units at 2,500 tasks, while FIFO had a shorter makespan at 500 and 10,000 tasks.

## Complexity comparison

Let `V` be the number of tasks, `E` the number of dependency edges, and `S` the number of
servers. Both implementations have the documented worst-case upper bound
`O(E + VS + V log(V + 1) + S log(S + 1))` because both use a completion heap and sorted
ready batches. LPT additionally maintains a priority heap for eligible tasks; FIFO uses a
deque. Both use `O(V + S)` additional storage, including the returned schedule.

## Limitations

The measurements cover one deterministic synthetic workload family and one computer.
They do not establish that either heuristic always produces a shorter makespan. Both
strategies can leave capacity idle when their selected ready task is blocked, and LPT is
not an optimality algorithm. Memory consumption was not measured because makespan already
provides the required additional comparison measure.
