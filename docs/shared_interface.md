# Shared Interface

This document defines the integration contract between the input/graph workstream and
the scheduling workstream. Both implementations use the same task, server, graph, and
schedule records so the FIFO and priority algorithms can be evaluated under identical
conditions.

## Language and numeric conventions

- The project targets C++17 and uses only the C++ standard library.
- Simulated time and resource quantities use signed 64-bit integers.
- Durations, task requirements, and server capacities must be positive.
- Task and server positions are represented by `std::size_t` indices.
- Execution intervals are half-open: `[startTime, finishTime)`.
- Scheduling runtime is stored as integer nanoseconds measured with
  `std::chrono::steady_clock`.

## Shared records

`Task` stores its identifier, duration, CPU and memory requirements, dependency
identifiers, and original CSV position.

`Server` stores its identifier, CPU and memory capacities, and original CSV position.

`DependencyGraph` stores:

- a task-ID-to-index lookup table;
- outgoing edges from each prerequisite to its dependent tasks;
- prerequisite indices for each task; and
- initial in-degree values that scheduling algorithms copy before mutation.

`ScheduleEntry` identifies a task and server by index and records its start and finish
times.

`ScheduleResult` identifies the algorithm, contains every generated schedule entry,
records the scheduler-reported makespan, and records scheduling runtime in nanoseconds.

`EvaluationResult` contains an independent feasibility decision, the independently
calculated makespan, and readable validation errors.

## Stable function signatures

```cpp
std::vector<Task> loadTasks(const std::string& path);
std::vector<Server> loadServers(const std::string& path);
void validateInput(const std::vector<Task>& tasks,
                   const std::vector<Server>& servers);

DependencyGraph buildDependencyGraph(const std::vector<Task>& tasks);
std::vector<std::size_t> topologicalSort(const DependencyGraph& graph);
void validateGraph(const std::vector<Task>& tasks,
                   const DependencyGraph& graph);

ScheduleResult scheduleFIFO(const std::vector<Task>& tasks,
                            const std::vector<Server>& servers,
                            const DependencyGraph& graph);
ScheduleResult schedulePriorityLPT(const std::vector<Task>& tasks,
                                   const std::vector<Server>& servers,
                                   const DependencyGraph& graph);

EvaluationResult evaluateSchedule(const std::vector<Task>& tasks,
                                  const std::vector<Server>& servers,
                                  const DependencyGraph& graph,
                                  const ScheduleResult& schedule);

void printResults(const std::vector<Task>& tasks,
                  const std::vector<Server>& servers,
                  const ScheduleResult& schedule,
                  const EvaluationResult& evaluation,
                  std::ostream& output);
```

Input and graph functions throw standard exceptions with user-facing messages when
validation fails. Scheduling functions follow the same convention for infeasible or
no-progress states. The command-line layer catches these exceptions and returns a
nonzero exit status.

## Scheduling policies

Both algorithms use the same event-driven execution model, dependency graph, resource
constraints, and first-compatible-server rule. FIFO selects the oldest eligible task.
Priority LPT selects the eligible task with greatest duration and uses original CSV order
as a deterministic tie-breaker.

Simultaneous completions are all processed before new tasks start. Resources are
released before allocations at the same simulated time. Dependencies are released only
when their prerequisite tasks complete.

## Ownership boundary

The input/graph workstream owns shared models, CSV parsing, graph construction,
topological validation, independent evaluation, output, and command-line integration.
The scheduling workstream owns the implementation of `scheduleFIFO()` and
`schedulePriorityLPT()`, its internal scheduling helpers, scheduler tests, and benchmark
generation. Changes to this contract must be coordinated before either implementation
depends on them.
