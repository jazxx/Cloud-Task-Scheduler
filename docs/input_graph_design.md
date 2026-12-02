# Input, Graph, and Evaluation Design

## Responsibilities

This component turns task and server CSV records into validated in-memory structures,
builds the dependency graph, rejects cyclic workloads, and independently verifies
generated schedules.

## Input format and validation

The task header is exactly:

```text
task_id,duration,cpu,memory,dependencies
```

The server header is exactly:

```text
server_id,cpu_capacity,memory_capacity
```

Whitespace surrounding fields is trimmed, blank data lines are ignored, and both LF and
CRLF are supported. The parser deliberately implements the documented simple CSV format
rather than general RFC-style quoted fields. A quote is rejected instead of being
silently interpreted incorrectly.

Numeric parsing uses `std::from_chars` into signed 64-bit values. This distinguishes
malformed text from range overflow and prevents partial values such as `12abc` from being
accepted. Every duration, task resource requirement, and server capacity must be
positive.

Validation rejects:

- missing, unreadable, empty, and header-only files;
- incorrect headers or column counts;
- empty and duplicate identifiers;
- malformed, overflowing, zero, or negative numeric values;
- empty, duplicate, unknown, or self-dependencies;
- an empty server collection; and
- tasks that cannot fit on any server.

Task dependencies may reference records appearing later in the file because identifier
resolution happens after the full task collection is available.

## Dependency graph

An edge from task A to task B means B depends on A. `DependencyGraph` stores both the
outgoing adjacency list and each task's prerequisite list. The latter lets the evaluator
check dependencies without reconstructing reverse edges.

Kahn's algorithm copies the original in-degree vector before traversal. Therefore graph
validation never consumes the dependency state needed by a scheduler. Zero-in-degree
tasks and outgoing neighbors are encountered deterministically according to task input
order.

If the topological ordering contains fewer entries than the task count, at least one
cycle exists and the input is rejected.

## Independent schedule evaluator

The evaluator does not reuse the scheduler's resource state. It checks:

- exactly one schedule entry per task;
- valid task and server indices;
- nonnegative starts and overflow-safe finish arithmetic;
- `finish = start + duration`;
- all prerequisites finish before or at dependent start;
- CPU and memory capacity at every event;
- the reported makespan; and
- nonnegative runtime measurement.

Resource evaluation creates allocation and release events for each server and sorts them
by time. Releases are processed before allocations at the same timestamp, matching
half-open intervals `[start, finish)` and allowing immediate resource reuse.

## Error handling

Parsing and graph functions throw standard exceptions with readable context. File-record
errors include the input path and line number when available. The command-line layer
catches errors, prints one diagnostic, and returns a nonzero status without hanging or
crashing.
