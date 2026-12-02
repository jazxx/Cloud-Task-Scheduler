# Input, Graph, and Evaluation Complexity

## Variables

- `B`: total number of characters in the task and server CSV files.
- `V`: number of tasks.
- `E`: number of dependency edges.
- `S`: number of servers.
- `N`: number of schedule entries. A valid complete schedule has `N = V`.
- `N_s`: number of entries assigned to server `s`, with `sum(N_s) = N`.

Hash-table operations are expected `Theta(1)` unless otherwise stated. Vector insertion
is amortized `Theta(1)`.

## CSV input

Every input character is inspected a constant number of times while records and
dependency lists are split. Expected input time is `Theta(B)`. Identifier and dependency
sets require `O(V + E + S)` auxiliary storage while parsing, in addition to the returned
task and server records.

With adversarial hash collisions, a single unordered lookup can degrade to `O(V)` or
`O(S)`, so identifier validation has a weaker worst-case bound. The expected bound is the
appropriate model for ordinary standard-library hash tables and non-adversarial course
datasets.

## Graph construction

Creating the task lookup and resolving every dependency takes expected
`Theta(V + E)` time. The graph stores the lookup, two adjacency directions, and in-degree
array in `Theta(V + E)` total space.

Under worst-case hash collisions, identifier insertion and dependency resolution can
degrade toward `O(V^2 + EV)` time.

## Topological sorting and cycle detection

Kahn's algorithm enqueues each task at most once and examines each outgoing edge once:

- Time: `Theta(V + E)`.
- Auxiliary space: `Theta(V)` for the copied in-degrees, queue, and output ordering.

Cycle detection is part of the same traversal and does not change these bounds.

## Schedule evaluation

Counting occurrences and checking entry fields takes `Theta(N + V)`. Dependency checks
take `Theta(E)` for a complete schedule. Each entry produces two resource events, and the
events are sorted independently per server:

```text
sum over servers of O(N_s log N_s) <= O(N log N)
```

The evaluator therefore uses:

- Time: `O(V + E + N log N)`; for a complete schedule,
  `O(E + V log V)`.
- Auxiliary space: `O(V + N + S)` beyond the existing task, server, graph, and schedule
  storage.

The sorting bound is tight when many tasks share a server and have distinct event times.
When entries are sparse across servers or `N` is very small, linear validation may
dominate.

## WfCommons conversion

For `V` specification tasks, `E` parent references, and `M` execution machines, the
converter uses expected `Theta(V + E + M)` time and `Theta(V + E + M)` working storage,
excluding JSON parser storage and output files.
