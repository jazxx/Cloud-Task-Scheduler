# Input, Graph, and Evaluator Test Results

## Environment and commands

- Platform: Apple arm64 macOS.
- Compiler invoked as `g++`: Apple Clang 17.0.0.
- Warning build: `make test-input-graph`
- Sanitizer build used AddressSanitizer and UndefinedBehaviorSanitizer with `-O1 -g`.

Both commands were executed successfully. The warning build produced no compiler
warnings. The normal and sanitized executions each reported **34 passed, 0 failed**.

## Executed cases

| Test | Input or scenario | Expected result | Actual result | Pass/Fail |
| --- | --- | --- | --- | --- |
| 1 | Valid five-task CSV and two servers | Load and validate graph | Expected in-degrees and order | Pass |
| 2 | Forward dependency references | Resolve after full file load | Order `T3,T1,T2` | Pass |
| 3 | Whitespace and CRLF | Normalize fields and lines | Two records loaded | Pass |
| 4 | Truly empty task file | Informative error | Empty-file error | Pass |
| 5 | Missing task file | Informative error | Filename-specific error | Pass |
| 6 | Missing server file | Informative error | Filename-specific error | Pass |
| 7 | Header-only task file | Reject no records | No-task-record error | Pass |
| 8 | Header-only server file | Reject no records | No-server-record error | Pass |
| 9 | Incorrect task header | Reject format | Header error | Pass |
| 10 | Too few task columns | Reject malformed row | Column-count error | Pass |
| 11 | Quoted field | Reject unsupported format | Quoted-field error | Pass |
| 12 | Nonnumeric duration | Reject value | Numeric error | Pass |
| 13 | Integer overflow | Reject value | 64-bit range error | Pass |
| 14 | Zero duration | Reject value | Positive-integer error | Pass |
| 15 | Negative CPU | Reject value | Positive-integer error | Pass |
| 16 | Duplicate task ID | Reject duplicate | Duplicate-ID error | Pass |
| 17 | Duplicate server ID | Reject duplicate | Duplicate-ID error | Pass |
| 18 | Repeated dependency | Reject duplicate edge | Duplicate-dependency error | Pass |
| 19 | Self-dependency | Reject edge | Self-dependency error | Pass |
| 20 | Unknown dependency | Reject reference | Unknown-dependency error | Pass |
| 21 | Three-task cycle | Reject graph | Cycle error | Pass |
| 22 | Task exceeds every server | Reject workload | Infeasibility error | Pass |
| 23 | 100-task chain | Sort all tasks | All 100 returned in order | Pass |
| 24 | Converted WfCommons CSV | Accept converted records | Valid graph order | Pass |
| 25 | Manually calculated sample schedule | Accept schedule | Feasible, makespan 12 | Pass |
| 26 | Resource reuse at exact finish | Accept half-open intervals | Feasible reuse | Pass |
| 27 | Missing schedule entry | Reject schedule | Missing-task error | Pass |
| 28 | Duplicate schedule entry | Reject schedule | Duplicate-task error | Pass |
| 29 | Dependent starts early | Reject schedule | Dependency-timing error | Pass |
| 30 | CPU over-allocation | Reject schedule | CPU-capacity error | Pass |
| 31 | Memory over-allocation | Reject schedule | Memory-capacity error | Pass |
| 32 | Incorrect finish arithmetic | Reject schedule | Duration error | Pass |
| 33 | Unknown server index | Reject schedule | Server-index error | Pass |
| 34 | Incorrect reported makespan | Reject schedule | Makespan mismatch | Pass |

## Converter checks

The WfCommons converter was executed against the committed minimal fixture. Its task and
server CSV files matched the committed expected files exactly.

A smoke conversion of `montage-chameleon-2mass-10d-001.json` produced 4,846 task records
and 5 server records. This validates the optional conversion path. The final integrated
scheduling comparison uses the deterministic generator documented in
`docs/experimental_results.md`.
