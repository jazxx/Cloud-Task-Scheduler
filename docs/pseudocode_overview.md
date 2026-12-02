# Algorithm Pseudocode Overview

This pseudocode is the design checkpoint for the shared application flow. Detailed
component pseudocode may refine helper operations without changing the shared contract.

## Main application

```text
REQUIRE task CSV path, server CSV path, and optional algorithm selection

tasks   <- loadTasks(task path)
servers <- loadServers(server path)
validateInput(tasks, servers)

graph <- buildDependencyGraph(tasks)
validateGraph(tasks, graph)

IF FIFO was requested
    fifoSchedule <- scheduleFIFO(tasks, servers, graph)
    fifoEvaluation <- evaluateSchedule(tasks, servers, graph, fifoSchedule)
    printResults(tasks, servers, fifoSchedule, fifoEvaluation)

IF priority was requested
    prioritySchedule <- schedulePriorityLPT(tasks, servers, graph)
    priorityEvaluation <- evaluateSchedule(tasks, servers, graph, prioritySchedule)
    printResults(tasks, servers, prioritySchedule, priorityEvaluation)

RETURN success only when every requested schedule is feasible
```

## CSV loading and validation

```text
OPEN the requested file or report filename-specific error
READ and validate the exact header

FOR each remaining non-empty record
    split the supported unquoted CSV columns
    trim surrounding whitespace and carriage returns
    require the expected number of fields
    parse numeric fields as positive 64-bit integers
    reject malformed values and numeric overflow
    reject empty or duplicate identifiers
    split task dependencies on semicolons
    reject empty dependency tokens and duplicates within one task
    preserve original record order

REJECT a file with no data records
RETURN parsed records
```

## Dependency graph construction

```text
CREATE a task-ID-to-index map
REJECT duplicate task identifiers

FOR each task
    FOR each declared dependency identifier
        reject unknown dependency
        reject self-dependency
        resolve dependency identifier to task index
        append current task to dependency's outgoing adjacency list
        append dependency to current task's prerequisite list
        increment current task's initial in-degree

RETURN graph without mutating its initial in-degrees
```

## Topological sort and cycle detection

```text
workingInDegree <- copy graph.initialInDegree
ready <- all zero-in-degree task indices in original input order
ordering <- empty list

WHILE ready is not empty
    task <- remove front of ready
    append task to ordering
    FOR each dependent of task
        decrement workingInDegree[dependent]
        IF it becomes zero
            add dependent to ready

IF ordering size differs from task count
    REPORT cyclic dependency error

RETURN ordering
```

## Event-driven scheduling framework

```text
VERIFY every task can fit on at least one server
available resources <- server capacities
unfinishedDependencies <- copy graph.initialInDegree
ready tasks <- all zero-in-degree tasks using strategy ordering
running tasks <- empty
currentTime <- 0

WHILE completed task count is less than total task count
    WHILE the selected ready task can start under the strategy rules
        find first compatible server in input order
        reserve CPU and memory
        record [currentTime, currentTime + duration)
        add task completion to running tasks

    IF every task is complete
        STOP

    IF no task is running
        REPORT no-progress error

    currentTime <- earliest running completion time
    completedNow <- every task completing at currentTime
    release all resources for completedNow
    update dependency counts for all completedNow
    collect newly eligible tasks
    add newly eligible tasks in deterministic strategy order

RETURN completed schedule and measured scheduling runtime
```

FIFO uses queue order and does not bypass a blocked queue head. Priority LPT selects the
longest ready duration, breaking equal durations by original CSV order.

## Independent schedule evaluation

```text
CHECK every task appears exactly once
CHECK every task and server index is valid
CHECK start time is nonnegative
CHECK finish time equals start time plus task duration without overflow
CHECK every prerequisite finishes no later than dependent start

FOR each server
    create resource events from schedule entries
    order simultaneous events so releases occur before allocations
    sweep events while tracking CPU and memory use
    CHECK use never exceeds capacity and never becomes negative

calculatedMakespan <- maximum finish time
CHECK calculatedMakespan equals reported makespan
RETURN feasibility, calculated makespan, and every detected error
```
