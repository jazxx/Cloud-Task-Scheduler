# Input and Graph Debugging Log

## Zero-duration WfCommons execution records

- **Description:** The initial converter required every `runtimeInSeconds` value to be
  strictly positive.
- **Reproduction:** Convert the real Montage instance
  `montage-chameleon-2mass-10d-001.json`.
- **Expected:** Produce scheduler-compatible positive integer durations.
- **Actual:** Conversion stopped at `mProject_ID0000002` because its measured runtime was
  zero.
- **Root cause:** WfCommons traces may record a valid nonnegative runtime of zero, while
  the scheduler requires a positive integer duration.
- **Resolution:** Accept nonnegative finite source runtimes, round positive values up, and
  map zero to one simulated time unit. Negative and non-finite values remain errors.
- **Retest:** The minimal zero-runtime fixture and the 4,846-task Montage instance both
  convert successfully.

## Simultaneous resource release and allocation

- **Description:** A schedule can finish one task and start another on the same server at
  the same timestamp.
- **Risk:** Processing allocations before releases would incorrectly report a capacity
  violation.
- **Resolution:** The evaluator models half-open intervals and sorts release events before
  allocation events at equal times.
- **Retest:** Two tasks using full server capacity over `[0,5)` and `[5,10)` are accepted.
