# Integration Verification

Date: December 2, 2026

This verification combines the input/graph branch with scheduler integration commit
`895bd18` from `feature/shared-interface`.

## Environment

- Platform: Apple arm64 macOS
- Compiler: Apple Clang 17.0.0, invoked through `c++`/`g++`
- C++ standard: C++17

## Standard build and tests

Command:

```bash
make clean
make all test benchmark
```

Results:

- Application compiled successfully.
- Input/graph/evaluator tests: 34 passed, 0 failed.
- Scheduler tests: 23 passed, 0 failed.
- Combined total: 57 passed, 0 failed.
- Compiler warnings: none.
- Benchmark: completed successfully with the shared evaluator enabled for every schedule.

Measured benchmark output from this run:

| Tasks | Algorithm | Mean runtime (microseconds) | Sample SD (microseconds) | Makespan |
| ---: | --- | ---: | ---: | ---: |
| 500 | FIFO | 49.07 | 12.96 | 5692 |
| 500 | LPT | 92.43 | 20.49 | 5717 |
| 2500 | FIFO | 234.45 | 33.78 | 26616 |
| 2500 | LPT | 490.00 | 69.15 | 26605 |
| 10000 | FIFO | 639.01 | 48.31 | 107099 |
| 10000 | LPT | 1454.39 | 99.93 | 107609 |

Timing values are measured observations for this run, not theoretical guarantees.

## Sanitizer build

Command:

```bash
make sanitize
```

Results:

- Application compiled with AddressSanitizer and UndefinedBehaviorSanitizer.
- Input/graph/evaluator tests: 34 passed, 0 failed.
- Scheduler tests: 23 passed, 0 failed.
- Combined total: 57 passed, 0 failed.
- Sanitizer failures: none.
- Compiler warnings: none.

## Command-line sample

Command:

```bash
./cloud_scheduler data/samples/sample_tasks.csv \
  data/samples/sample_servers.csv --algorithm both
```

Both FIFO and Priority LPT produced independently valid five-task schedules. Both used
the expected assignment and timing:

| Task | Server | Start | Finish |
| --- | --- | ---: | ---: |
| T1 | S1 | 0 | 4 |
| T2 | S1 | 0 | 3 |
| T3 | S1 | 4 | 9 |
| T4 | S2 | 4 | 6 |
| T5 | S1 | 9 | 12 |

Both algorithms reported a makespan of 12 time units and scheduled 5 out of 5 tasks.

## Integration correction

The benchmark target originally named the nonexistent
`tools/scheduler_benchmark.cpp`. The actual source is
`tools/scheduling_benchmark.cpp`. The target now also links `src/evaluation.cpp` and
defines `USE_SHARED_EVALUATOR`, so each generated schedule is independently validated by
the shared evaluator.
