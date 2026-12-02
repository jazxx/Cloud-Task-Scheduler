# Scheduling design

Both strategies share one event loop, use half-open execution intervals, and
dispatch to the first compatible server in CSV order. Result indices refer to
the supplied vectors. A completion heap advances simulated time without
scanning empty timestamps. All resources from a completion batch are released
before the next dispatch, and dependency counters change only at completion.

Preflight checks static feasibility. If unfinished work remains without a
running task after dispatch stops, the scheduler throws a readable exception.
Finish times are checked before addition. LPT is a heuristic whose strict
blocking and resource placement can affect the resulting makespan.

## Benchmark method

Generate reproducible DAGs and resource requirements from a fixed seed. Run
both algorithms on identical tasks, graph, and servers for each of at least
three sizes. Repeat and alternate execution order. Report mean and sample
standard deviation of scheduler runtime, plus simulated makespan. Use
steady-clock timing inside scheduling so workload generation, validation of
the resulting schedule, and printing are outside the timed interval. Check
each schedule's feasibility and record the compiler, flags, machine, seed,
sizes, and repeat counts with the results.
