# Scheduling complexity

Let V be the number of tasks, E the number of dependency edges, and S the
number of servers. Assume valid inputs, successful allocations, and
constant-time comparisons and arithmetic on indices and numeric records.

Static feasibility and first-fit dispatch each perform at most O(VS)
server checks. Dispatch searches include at most V successful searches and
one failed search per distinct completion timestamp (at most V). Each edge
is visited once. Each task enters and leaves the completion heap once,
costing O(V log(V+1)) in total. Sorting ready batches costs at most
O(V log(V+1)) across all batches. FIFO's ready operations add O(V), and
LPT's heap operations add O(V log(V+1)). Stable sorting the servers costs
O(S log(S+1)) with a temporary buffer and up to O(S log²(S+1)) without it.

With a buffered server sort, both policies therefore have worst-case upper
bound O(E + VS + V log(V+1) + S log(S+1)). This is an upper bound, not a
claim that all terms are tight for every workload. With a single server
and a dependency chain, the heaps and ready batches hold at most one task,
so the scheduling work is Θ(V + E) for either policy.

Both policies use O(V + S) additional storage, including the output,
copied in-degrees, ready and completion queues, and server bookkeeping.
The supplied adjacency lists are not copied.
