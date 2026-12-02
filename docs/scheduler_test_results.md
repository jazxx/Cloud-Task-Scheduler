# Scheduler test results

Run from the repository root with a C++17 compiler.

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/scheduler.cpp tests/scheduler_tests.cpp -o /tmp/cts-scheduler-tests
/tmp/cts-scheduler-tests

c++ -std=c++17 -Wall -Wextra -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude src/scheduler.cpp tests/scheduler_tests.cpp -o /tmp/cts-scheduler-sanitized
/tmp/cts-scheduler-sanitized
```

Both executions reported **23 passed, 0 failed**. Apple clang 21.0.0 emitted
no warnings with the listed flags. The sanitizer run emitted no diagnostics.

Tests compare manually calculated dispatch rows and makespans, or check
the expected exception. They exercise independent work, chains, forks and
joins, simultaneous completions, both resource limits, CSV ordering with
shuffled storage, strict blocking, impossible tasks, no progress, time
overflow, empty scheduling, and repeated 100- and 5,000-task schedules.

The final merged application links these scheduler components with the input, graph, CLI,
output, and shared evaluator. Complete workflow results and four automated CLI cases are
recorded in `docs/integration_verification.md`.
