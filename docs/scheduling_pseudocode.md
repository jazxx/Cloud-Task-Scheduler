# Scheduler pseudocode

Copy in-degrees and available resources. Sort server indices by original CSV
position. Reject any task whose requirements exceed every server's capacity.
Set time to zero and enqueue all zero-in-degree tasks in original CSV order.

While there are unfinished tasks:

1. Inspect the selected ready task. Scan servers in CSV order for the first one
   with sufficient available CPU and memory. If none fits, leave the selected
   task ready and stop dispatching for this timestamp.
2. Before dispatching, check that duration is at most the maximum simulated
   time minus the current time. Reserve CPU and memory, remove the ready
   task, append its schedule entry, and queue its completion by finish time.
   Repeat dispatch while there is a runnable selected task.
3. If the completion heap is empty with unfinished tasks, report no progress.
4. Advance to the earliest finish time. Pop all completions at that time and
   release their CPU and memory. Decrement outgoing dependency counts for
   the completed tasks. Collect each task whose count reaches zero.
5. Add the newly ready tasks in original CSV order. Continue until every
   task has completed, then return the entries, makespan, and elapsed time.

FIFO appends tasks to a queue and selects its front. LPT maintains a heap
ordered by decreasing duration, then increasing original CSV position.
Neither policy bypasses its selected task while it is blocked.
