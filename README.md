# Cloud Task Scheduler

Dependency-Aware Scheduling Across Resource-Constrained Servers

## Project overview

Cloud Task Scheduler is a C++17 command-line application that simulates assigning
computational tasks to servers while respecting task dependencies and limited CPU and
memory. It is intended for students, developers, and cloud-computing learners who want to
study deterministic scheduling behavior without deploying real cloud infrastructure.

The project is developed for EECE7205 Fundamentals of Computer Engineering by team
YA2M:

- Yasmein Asfour
- Ayham Makhamra

Repository: <https://github.com/jazxx/Cloud-Task-Scheduler>

## Algorithms

The completed application compares two strategies under the same workload, dependency,
resource, and server-selection rules:

1. **FIFO:** eligible tasks remain in the order in which they become ready. A blocked
   queue head is not bypassed.
2. **Priority LPT:** the eligible task with the longest duration is selected first;
   original CSV order breaks ties.

Both strategies use non-preemptive, event-driven simulated execution and choose the first
compatible server in server CSV order. LPT is a scheduling heuristic and does not
guarantee the optimal makespan.

## Project status

The application is complete. It includes CSV input validation, dependency-graph
construction and cycle detection, FIFO and Priority LPT scheduling, independent schedule
evaluation, formatted command-line output, deterministic benchmarks, and automated
component and end-to-end tests.

## Repository structure

```text
include/        Shared C++ models and public interfaces
src/            Application, input, graph, scheduler, evaluator, and output sources
data/samples/   Small manually verifiable CSV examples
tests/          Component tests and invalid-input fixtures
tools/          Workload and WfCommons conversion utilities
docs/           Design, pseudocode, complexity, tests, and experiment evidence
```

## Requirements

- A C++17 compiler such as GCC or Clang
- GNU Make
- Python 3 only for the optional WfCommons converter

No external C++ libraries are required.

## Build

```bash
make all
```

Equivalent direct compilation command:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -Iinclude \
  src/main.cpp src/input.cpp src/graph.cpp src/scheduler.cpp \
  src/evaluation.cpp src/output.cpp -o cloud_scheduler
```

## Run

```bash
./cloud_scheduler data/samples/sample_tasks.csv \
  data/samples/sample_servers.csv --algorithm fifo

./cloud_scheduler data/samples/sample_tasks.csv \
  data/samples/sample_servers.csv --algorithm priority

./cloud_scheduler data/samples/sample_tasks.csv \
  data/samples/sample_servers.csv --algorithm both

./cloud_scheduler data/samples/priority_demo_tasks.csv \
  data/samples/priority_demo_servers.csv --algorithm both
```

When `--algorithm` is omitted, both algorithms are selected.

Output reports the strategy, task and server counts, assignment table, feasibility,
scheduled-task count, makespan, and scheduling runtime in microseconds.

## Task CSV format

```csv
task_id,duration,cpu,memory,dependencies
T1,4,2,4,
T2,3,2,2,
T3,5,4,4,T1
T4,2,2,2,T1;T2
T5,3,2,4,T3;T4
```

- IDs must be unique and nonempty.
- Duration, CPU, and memory must be positive 64-bit integers.
- Dependencies are separated with semicolons.
- An empty dependency field means the task has no prerequisites.
- Forward references are permitted.
- Task CSV order supplies deterministic tie-breaking.

## Server CSV format

```csv
server_id,cpu_capacity,memory_capacity
S1,4,8
S2,4,8
```

Capacities must be positive 64-bit integers. Server CSV order controls the
first-compatible-server search.

The parser trims common surrounding whitespace and accepts LF or CRLF line endings.
General quoted CSV fields are intentionally unsupported and are rejected with a clear
error.

## Testing

Build the application and run all 61 automated checks with:

```bash
make all test
```

The combined test target runs 34 input/graph/evaluator tests, 23 scheduler tests, and four
complete CLI integration cases. Individual suites are available with:

```bash
make test-input-graph
make test-scheduler
make test-cli
```

The suite covers normal inputs, forward references, cycles, missing files, malformed
CSV, numeric overflow, duplicate identifiers, invalid dependencies, infeasible tasks,
a 100-task graph, and deliberately invalid schedules.

Run the complete test suite with AddressSanitizer and UndefinedBehaviorSanitizer:

```bash
make sanitize
```

Test evidence is recorded in [`docs/input_graph_test_results.md`](docs/input_graph_test_results.md),
[`docs/scheduler_test_results.md`](docs/scheduler_test_results.md), and
[`docs/integration_verification.md`](docs/integration_verification.md).

## Reproduce the algorithm comparison

```bash
make benchmark
```

The benchmark deterministically generates workloads of 500, 2,500, and 10,000 tasks,
runs each strategy 30 times after two warmups, and checks every schedule with the shared
evaluator. Generation details, measurement conditions, and results are documented in
[`docs/experimental_results.md`](docs/experimental_results.md).

## WfCommons Montage conversion

The optional standard-library Python converter transforms WfFormat instances into the
project CSV format:

```bash
python3 tools/convert_wfcommons.py instance.json tasks.csv servers.csv
```

Conversion rules and defaults are documented in
[`docs/wfcommons_conversion.md`](docs/wfcommons_conversion.md).

## Evaluation metrics

Both algorithms are compared using identical inputs and conditions. Primary metrics are:

- independent schedule feasibility;
- simulated makespan; and
- actual scheduling runtime measured with `std::chrono::steady_clock`.

Final experiments use repeated runs at multiple input sizes and clearly separate measured
results from theoretical complexity.

## Known limitations

- The project simulates scheduling; it does not execute cloud jobs.
- General quoted CSV fields are not supported.
- Resource requirements and durations are integer units.
- LPT is heuristic and may not minimize makespan.
- WfCommons traces that omit resource measurements require documented conversion
  defaults.
- FIFO deliberately does not bypass a blocked queue head, which can leave usable capacity
  idle.
- Benchmark conclusions are limited to one deterministic synthetic workload family and
  one test machine.

## Data attribution

The committed comparison benchmark uses deterministic synthetic data generated by
[`tools/scheduling_benchmark.cpp`](tools/scheduling_benchmark.cpp). The optional converter
supports the [WfCommons WfInstances collection](https://github.com/wfcommons/WfInstances),
including Pegasus Montage workflows. WfCommons is acknowledged as an external workflow
format and data source; converted datasets should retain their source instance name and
URL.

## Collaboration history

- [PR #1](https://github.com/jazxx/Cloud-Task-Scheduler/pull/1): Ayham's FIFO and Priority
  LPT implementation, scheduler tests, and comparison benchmark.
- [PR #2](https://github.com/jazxx/Cloud-Task-Scheduler/pull/2): Yasmein's CSV input,
  dependency graph, evaluator, CLI integration, conversion tool, and integration
  verification.

The repository history preserves each contributor's programming and testing commits.
